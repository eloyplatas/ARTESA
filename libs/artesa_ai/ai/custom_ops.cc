/*
 * Copyright (C) 2026 Artesa
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version.
 */

#include <algorithm>
#include <atomic>
#include <climits>
#include <cmath>
#include <cstring>
#include <mutex>
#include <thread>
#include <vector>

#include "ai/ort/onnxruntime_c_api.h"
#include "ai/custom_ops.h"

using namespace ArtesaAI;

void
ArtesaAI::selective_scan (float const* u, float const* delta, float const* a, float const* b, float const* c,
                          float const* d, float const* z, float* y, long B, long T, long C, long N)
{
	/* work items: (batch, block of channels); each keeps its states in a
	 * small local array and walks the frames in order */
	long const CB    = 64;
	long const nblk  = (C + CB - 1) / CB;
	long const items = B * nblk;
	std::atomic<long> next (0);

	auto worker = [&] () {
		std::vector<float> h ((size_t)(CB * N));
		long it;
		while ((it = next++) < items) {
			long const bi = it / nblk;
			long const c0 = (it % nblk) * CB;
			long const c1 = std::min (C, c0 + CB);
			std::fill (h.begin (), h.end (), 0.f);
			for (long t = 0; t < T; ++t) {
				size_t const row = (size_t)(bi * T + t);
				float const* ut = u + row * C;
				float const* dt = delta + row * C;
				float const* zt = z + row * C;
				float const* bt = b + row * N;
				float const* ct = c + row * N;
				float*       yt = y + row * C;
				for (long ch = c0; ch < c1; ++ch) {
					float const step  = dt[ch];
					float const x     = ut[ch];
					float const drive = step * x;
					float const* ar   = a + (size_t)ch * N;
					float*       hs   = h.data () + (size_t)(ch - c0) * N;
					float        out  = 0.f;
					for (long n = 0; n < N; ++n) {
						hs[n] = expf (step * ar[n]) * hs[n] + drive * bt[n];
						out += hs[n] * ct[n];
					}
					out += x * d[ch];
					float const g = zt[ch];
					yt[ch] = out * (g / (1.f + expf (-g)));
				}
			}
		}
	};

	unsigned const hw = std::max (1u, std::thread::hardware_concurrency ());
	unsigned const nt = (unsigned)std::min<long> ((long)hw, items);
	if (nt <= 1) {
		worker ();
		return;
	}
	std::vector<std::thread> threads;
	for (unsigned i = 0; i < nt; ++i) {
		threads.emplace_back (worker);
	}
	for (auto& t : threads) {
		t.join ();
	}
}

namespace {

OrtApi const* g_api = 0;

struct ScanKernel {
	OrtApi const* api;
};

void* ORT_API_CALL
scan_create_kernel (OrtCustomOp const*, OrtApi const* api, OrtKernelInfo const*)
{
	ScanKernel* k = new ScanKernel;
	k->api = api;
	return k;
}

char const* ORT_API_CALL scan_name (OrtCustomOp const*) { return "ArtesaSelectiveScan"; }
char const* ORT_API_CALL scan_provider (OrtCustomOp const*) { return "CPUExecutionProvider"; }
ONNXTensorElementDataType ORT_API_CALL scan_type (OrtCustomOp const*, size_t) { return ONNX_TENSOR_ELEMENT_DATA_TYPE_FLOAT; }
size_t ORT_API_CALL scan_inputs (OrtCustomOp const*) { return 7; }
size_t ORT_API_CALL scan_outputs (OrtCustomOp const*) { return 1; }
OrtCustomOpInputOutputCharacteristic ORT_API_CALL scan_required (OrtCustomOp const*, size_t) { return INPUT_OUTPUT_REQUIRED; }
OrtMemType ORT_API_CALL scan_memtype (OrtCustomOp const*, size_t) { return OrtMemTypeDefault; }
int ORT_API_CALL scan_one (OrtCustomOp const*) { return 1; }
int ORT_API_CALL scan_zero (OrtCustomOp const*) { return 0; }
int ORT_API_CALL scan_end (OrtCustomOp const*) { return INT_MAX; }
size_t ORT_API_CALL scan_no_alias (int** in, int** out) { *in = 0; *out = 0; return 0; }
void ORT_API_CALL scan_release_alias (int*, int*) {}

void ORT_API_CALL
scan_compute (void* kernel, OrtKernelContext* ctx)
{
	OrtApi const* api = static_cast<ScanKernel*> (kernel)->api;
	auto ok = [api] (OrtStatus* st) {
		if (st) {
			api->ReleaseStatus (st);
			return false;
		}
		return true;
	};
	OrtValue const* in[7];
	float const*    p[7];
	std::vector<int64_t> shp[7];
	for (size_t i = 0; i < 7; ++i) {
		void* data = 0;
		OrtTensorTypeAndShapeInfo* info = 0;
		size_t nd = 0;
		if (!ok (api->KernelContext_GetInput (ctx, i, &in[i])) ||
		    !ok (api->GetTensorMutableData (const_cast<OrtValue*> (in[i]), &data)) ||
		    !ok (api->GetTensorTypeAndShape (in[i], &info))) {
			return;
		}
		p[i] = static_cast<float const*> (data);
		bool const good = ok (api->GetDimensionsCount (info, &nd));
		shp[i].resize (nd);
		bool const good2 = good && ok (api->GetDimensions (info, shp[i].data (), nd));
		api->ReleaseTensorTypeAndShapeInfo (info);
		if (!good2) {
			return;
		}
	}
	if (shp[0].size () != 3 || shp[2].size () != 2) {
		return;
	}
	long const B = (long)shp[0][0], T = (long)shp[0][1], C = (long)shp[0][2], N = (long)shp[2][1];
	OrtValue* out = 0;
	void* od = 0;
	if (!ok (api->KernelContext_GetOutput (ctx, 0, shp[0].data (), 3, &out)) || !out ||
	    !ok (api->GetTensorMutableData (out, &od))) {
		return;
	}
	selective_scan (p[0], p[1], p[2], p[3], p[4], p[5], p[6], static_cast<float*> (od), B, T, C, N);
}

void ORT_API_CALL
scan_destroy (void* kernel)
{
	delete static_cast<ScanKernel*> (kernel);
}

OrtCustomOp       g_scan_op;
OrtCustomOpDomain* g_domain = 0;
std::mutex        g_lock;

} // namespace

OrtCustomOpDomain*
ArtesaAI::custom_op_domain (OrtApi const* api, int api_version, std::string& error)
{
	std::lock_guard<std::mutex> lm (g_lock);
	if (g_domain) {
		return g_domain;
	}
	memset (&g_scan_op, 0, sizeof (g_scan_op));
	/* ORT reads only the members that exist at this version */
	g_scan_op.version                     = (uint32_t)std::min (api_version, ORT_API_VERSION);
	g_scan_op.CreateKernel                = scan_create_kernel;
	g_scan_op.GetName                     = scan_name;
	g_scan_op.GetExecutionProviderType    = scan_provider;
	g_scan_op.GetInputType                = scan_type;
	g_scan_op.GetInputTypeCount           = scan_inputs;
	g_scan_op.GetOutputType               = scan_type;
	g_scan_op.GetOutputTypeCount          = scan_outputs;
	g_scan_op.KernelCompute               = scan_compute;
	g_scan_op.KernelDestroy               = scan_destroy;
	g_scan_op.GetInputCharacteristic      = scan_required;
	g_scan_op.GetOutputCharacteristic     = scan_required;
	g_scan_op.GetInputMemoryType          = scan_memtype;
	g_scan_op.GetVariadicInputMinArity    = scan_one;
	g_scan_op.GetVariadicInputHomogeneity = scan_one;
	g_scan_op.GetVariadicOutputMinArity   = scan_one;
	g_scan_op.GetVariadicOutputHomogeneity = scan_one;
	g_scan_op.GetStartVersion             = scan_one;
	g_scan_op.GetEndVersion               = scan_end;
	g_scan_op.GetMayInplace               = scan_no_alias;
	g_scan_op.ReleaseMayInplace           = scan_release_alias;
	g_scan_op.GetAliasMap                 = scan_no_alias;
	g_scan_op.ReleaseAliasMap             = scan_release_alias;
	(void)scan_zero;

	OrtCustomOpDomain* dom = 0;
	OrtStatus*         st  = api->CreateCustomOpDomain ("ai.onnx.contrib", &dom);
	if (!st) {
		st = api->CustomOpDomain_Add (dom, &g_scan_op);
	}
	if (st) {
		error = std::string ("custom operators: ") + api->GetErrorMessage (st);
		api->ReleaseStatus (st);
		return 0;
	}
	g_api    = api;
	g_domain = dom;
	return g_domain;
}
