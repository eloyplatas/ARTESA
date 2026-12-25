/*
 * Copyright (C) 2026 Artesa
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version.
 */

#include <algorithm>
#include <cstdlib>
#include <filesystem>
#include <cstdio>
#include <cstring>
#include <set>

#include <dlfcn.h>
#include <link.h>
#include <sys/mman.h>
#include <unistd.h>

#include "pbd/file_archive.h"
#include "pbd/progress.h"

#include "ai/ort/onnxruntime_c_api.h"
#include "ai/custom_ops.h"
#include "ai/runtime.h"

using namespace ArtesaAI;
namespace fs = std::filesystem;

/* ONNX Runtime 1.16 (2023) or later. The C API is append-only, so a newer
 * header works with older libraries as long as only functions of the
 * negotiated version are called. */
static const int min_api_version = 16;

std::string
ArtesaAI::device_name (Device d)
{
	switch (d) {
		case Device::Auto:     return "Auto";
		case Device::CPU:      return "CPU";
		case Device::CUDA:     return "CUDA";
		case Device::MIGraphX: return "MIGraphX";
		case Device::ROCm:     return "ROCm";
		case Device::OpenVINO: return "OpenVINO";
	}
	return "Auto";
}

Device
ArtesaAI::device_from_name (std::string const& n)
{
	for (Device d : all_devices ()) {
		if (device_name (d) == n) {
			return d;
		}
	}
	return Device::Auto;
}

std::vector<Device>
ArtesaAI::all_devices ()
{
	return { Device::Auto, Device::CPU, Device::CUDA, Device::MIGraphX, Device::ROCm, Device::OpenVINO };
}

static char const*
provider_of (Device d)
{
	switch (d) {
		case Device::CUDA:     return "CUDAExecutionProvider";
		case Device::MIGraphX: return "MIGraphXExecutionProvider";
		case Device::ROCm:     return "ROCMExecutionProvider";
		case Device::OpenVINO: return "OpenVINOExecutionProvider";
		default:               return "CPUExecutionProvider";
	}
}

/* ****************************************************************************/

namespace {

/** Turn an OrtStatus into a message (and release it). Returns true if it was an error. */
bool
failed (OrtApi const* api, OrtStatus* st, std::string& err)
{
	if (!st) {
		return false;
	}
	err = api->GetErrorMessage (st);
	api->ReleaseStatus (st);
	return true;
}

std::string
home ()
{
	char const* h = getenv ("HOME");
	return h ? h : "";
}

void
add_glob (std::vector<std::string>& out, fs::path const& dir, std::string const& prefix)
{
	std::error_code ec;
	if (!fs::is_directory (dir, ec)) {
		return;
	}
	std::vector<std::string> found;
	for (auto const& e : fs::directory_iterator (dir, ec)) {
		std::string const n = e.path ().filename ().string ();
		if (n.compare (0, prefix.size (), prefix) == 0 && n.find (".so") != std::string::npos) {
			found.push_back (e.path ().string ());
		}
	}
	/* prefer the most specific name (libonnxruntime.so.1.32.0 > libonnxruntime.so) */
	std::sort (found.begin (), found.end (), [] (std::string const& a, std::string const& b) { return a.size () > b.size (); });
	out.insert (out.end (), found.begin (), found.end ());
}

/** onnxruntime/capi folders of Python installs (pip install onnxruntime[-gpu]) */
void
add_python_wheels (std::vector<std::string>& out)
{
	std::vector<fs::path> roots = {
		fs::path (home ()) / ".local" / "lib",
		"/usr/local/lib",
		"/usr/lib",
	};
	if (char const* venv = getenv ("VIRTUAL_ENV")) {
		roots.push_back (fs::path (venv) / "lib");
	}
	/* pipx venvs */
	std::error_code ec;
	fs::path const pipx = fs::path (home ()) / ".local" / "share" / "pipx" / "venvs";
	if (fs::is_directory (pipx, ec)) {
		for (auto const& v : fs::directory_iterator (pipx, ec)) {
			roots.push_back (v.path () / "lib");
		}
	}
	for (auto const& r : roots) {
		if (!fs::is_directory (r, ec)) {
			continue;
		}
		for (auto const& py : fs::directory_iterator (r, ec)) {
			std::string const n = py.path ().filename ().string ();
			if (n.compare (0, 6, "python") != 0) {
				continue;
			}
			for (char const* sub : { "site-packages", "dist-packages" }) {
				add_glob (out, py.path () / sub / "onnxruntime" / "capi", "libonnxruntime.so");
			}
		}
	}
}

bool
has_gpu_providers (std::string const& lib)
{
	fs::path const dir = fs::path (lib).parent_path ();
	std::error_code ec;
	for (char const* p : { "libonnxruntime_providers_cuda.so", "libonnxruntime_providers_migraphx.so",
	                       "libonnxruntime_providers_rocm.so", "libonnxruntime_providers_openvino.so" }) {
		if (fs::exists (dir / p, ec)) {
			return true;
		}
	}
	return false;
}

} // namespace

/* ****************************************************************************/

Runtime&
Runtime::instance ()
{
	static Runtime* r = new Runtime (); /* never destroyed: sessions may outlive static destruction order */
	return *r;
}

Runtime::Runtime ()
	: _handle (0)
	, _api (0)
	, _env (0)
	, _cpu_memory (0)
{
}

std::vector<std::string>
Runtime::candidates (std::string const& configured)
{
	std::vector<std::string> c;

	if (!configured.empty ()) {
		std::string p = configured;
		if (p.size () > 1 && p[0] == '~' && p[1] == '/') {
			p = home () + p.substr (1);
		}
		std::error_code ec;
		if (fs::is_directory (p, ec)) {
			add_glob (c, fs::path (p), "libonnxruntime.so");
			add_glob (c, fs::path (p) / "lib", "libonnxruntime.so");
		} else {
			c.push_back (p);
		}
		return c;
	}

	std::vector<std::string> found;
	/* official releases unpacked by Artesa (onnxruntime-linux-x64[-gpu]-X.Y.Z/lib) */
	{
		std::error_code ec;
		fs::path const d = install_dir ();
		std::vector<fs::path> rel;
		if (fs::is_directory (d, ec)) {
			for (auto const& e : fs::directory_iterator (d, ec)) {
				if (e.path ().filename ().string ().compare (0, 11, "onnxruntime") == 0) {
					rel.push_back (e.path ());
				}
			}
		}
		std::sort (rel.rbegin (), rel.rend ()); /* newest version first */
		for (auto const& r : rel) {
			add_glob (found, r / "lib", "libonnxruntime.so");
		}
	}
	add_python_wheels (found);
	for (char const* d : { "/usr/local/lib", "/usr/lib/x86_64-linux-gnu", "/usr/lib/aarch64-linux-gnu", "/usr/lib64", "/usr/lib", "/opt/onnxruntime/lib" }) {
		add_glob (found, d, "libonnxruntime.so");
	}

	/* builds with GPU providers first, keep the order otherwise */
	std::stable_partition (found.begin (), found.end (), has_gpu_providers);

	std::set<std::string> seen;
	for (auto const& f : found) {
		std::error_code ec;
		std::string const canon = fs::weakly_canonical (f, ec).string ();
		if (seen.insert (canon).second) {
			c.push_back (f);
		}
	}
	/* last resort: whatever the dynamic linker finds */
	c.push_back ("libonnxruntime.so");
	c.push_back ("libonnxruntime.so.1");
	return c;
}

/** Plugins bring an ONNX Runtime of their own (PitchNet), often another version.
 * The dynamic linker takes any loaded library with the name that is asked for,
 * whatever its path, so they would get this one and fail to load. Give it
 * another name: the linker reads it from the library's (private) memory. */
static void
hide_library_name (void* handle)
{
#ifdef __linux__
	struct link_map* lm = 0;
	if (dlinfo (handle, RTLD_DI_LINKMAP, &lm) || !lm || !lm->l_ld) {
		return;
	}
	ElfW (Addr) strtab = 0;
	ElfW (Xword) soname = 0;
	bool has_name = false;
	for (ElfW (Dyn) const* d = lm->l_ld; d->d_tag != DT_NULL; ++d) {
		if (d->d_tag == DT_STRTAB) {
			strtab = d->d_un.d_ptr;
		} else if (d->d_tag == DT_SONAME) {
			soname   = d->d_un.d_val;
			has_name = true;
		}
	}
	if (!strtab || !has_name) {
		return;
	}
	if (strtab < lm->l_addr) {
		strtab += lm->l_addr; /* not relocated by the linker on some systems */
	}
	static char const from[] = "libonnxruntime";
	static char const to[]   = "libartesaonnxr"; /* as long */
	static_assert (sizeof (from) == sizeof (to), "the name has to be as long");

	char* const name = (char*)(strtab + soname);
	if (strncmp (name, from, sizeof (from) - 1)) {
		return;
	}
	uintptr_t const page  = sysconf (_SC_PAGESIZE);
	uintptr_t const begin = (uintptr_t)name & ~(page - 1);
	uintptr_t const end   = ((uintptr_t)name + sizeof (from) + page - 1) & ~(page - 1);
	if (mprotect ((void*)begin, end - begin, PROT_READ | PROT_WRITE)) {
		return;
	}
	memcpy (name, to, sizeof (to) - 1);
	mprotect ((void*)begin, end - begin, PROT_READ);
#endif
}

bool
Runtime::try_library (std::string const& path, std::string& error)
{
	void* h = dlopen (path.c_str (), RTLD_NOW | RTLD_LOCAL);
	if (!h) {
		char const* e = dlerror ();
		error = e ? e : "dlopen failed";
		return false;
	}

	typedef OrtApiBase const* (*GetApiBase) ();
	GetApiBase get_base = (GetApiBase)dlsym (h, "OrtGetApiBase");
	if (!get_base) {
		error = "not an ONNX Runtime library (no OrtGetApiBase)";
		dlclose (h);
		return false;
	}
	hide_library_name (h);

	OrtApiBase const* base = get_base ();
	OrtApi const*     api  = 0;
	int               ver  = ORT_API_VERSION;
	/* API version N ships with ONNX Runtime 1.N: ask for what the library
	 * has, so it does not print an error about a newer version */
	{
		int major = 0, minor = 0;
		if (sscanf (base->GetVersionString (), "%d.%d", &major, &minor) == 2 && major == 1 && minor < ver) {
			ver = minor;
		}
	}
	for (; ver >= min_api_version; --ver) {
		if ((api = base->GetApi (ver))) {
			break;
		}
	}
	if (!api) {
		error = std::string ("ONNX Runtime ") + base->GetVersionString () + " is too old (1.16 or later is needed)";
		dlclose (h);
		return false;
	}

	OrtEnv* env = 0;
	if (failed (api, api->CreateEnv (ORT_LOGGING_LEVEL_WARNING, "artesa", &env), error)) {
		dlclose (h);
		return false;
	}
	OrtMemoryInfo* mem = 0;
	if (failed (api, api->CreateCpuMemoryInfo (OrtArenaAllocator, OrtMemTypeDefault, &mem), error)) {
		api->ReleaseEnv (env);
		dlclose (h);
		return false;
	}

	_handle     = h;
	_api        = api;
	_env        = env;
	_cpu_memory = mem;

	_info.loaded      = true;
	_info.library     = path;
	_info.version     = base->GetVersionString ();
	_info.api_version = ver;
	_info.providers.clear ();
	_info.devices.clear ();

	char** provs = 0;
	int    n     = 0;
	std::string ignored;
	if (!failed (api, api->GetAvailableProviders (&provs, &n), ignored)) {
		for (int i = 0; i < n; ++i) {
			_info.providers.push_back (provs[i]);
		}
		api->ReleaseAvailableProviders (provs, n);
	}

	_info.devices.push_back (Device::CPU);
	for (Device d : { Device::CUDA, Device::MIGraphX, Device::ROCm, Device::OpenVINO }) {
		if (std::find (_info.providers.begin (), _info.providers.end (), provider_of (d)) != _info.providers.end ()) {
			_info.devices.push_back (d);
		}
	}
	return true;
}

bool
Runtime::load (std::string const& configured)
{
	std::lock_guard<std::mutex> lm (_lock);
	if (_info.loaded) {
		return true;
	}
	_info.searched.clear ();
	_info.error.clear ();

	std::string first_error;
	for (auto const& c : candidates (configured)) {
		std::string err;
		_info.searched.push_back (c);
		if (try_library (c, err)) {
			return true;
		}
		/* report the most useful error: a library that exists but did not work */
		if (first_error.empty () && err.find ("cannot open shared object") == std::string::npos) {
			first_error = c + ": " + err;
		}
	}
	_info.error = first_error.empty () ? "ONNX Runtime was not found" : first_error;
	return false;
}

bool
Runtime::loaded () const
{
	std::lock_guard<std::mutex> lm (_lock);
	return _info.loaded;
}

RuntimeInfo
Runtime::info () const
{
	std::lock_guard<std::mutex> lm (_lock);
	return _info;
}

bool
Runtime::append_provider (void* opts_ptr, Device d, std::string& error)
{
	OrtSessionOptions* opts = (OrtSessionOptions*)opts_ptr;

	switch (d) {
		case Device::CUDA: {
			OrtCUDAProviderOptionsV2* cuda = 0;
			if (failed (_api, _api->CreateCUDAProviderOptions (&cuda), error)) {
				return false;
			}
			char const* keys[] = { "device_id", "cudnn_conv_algo_search" };
			char const* vals[] = { "0", "HEURISTIC" };
			std::string ignored;
			failed (_api, _api->UpdateCUDAProviderOptions (cuda, keys, vals, 2), ignored);
			bool const bad = failed (_api, _api->SessionOptionsAppendExecutionProvider_CUDA_V2 (opts, cuda), error);
			_api->ReleaseCUDAProviderOptions (cuda);
			return !bad;
		}
		case Device::MIGraphX:
		case Device::ROCm: {
			/* stable C entry points exported by builds with these providers */
			typedef OrtStatus* (*AppendFn) (OrtSessionOptions*, int);
			char const* sym = d == Device::MIGraphX ? "OrtSessionOptionsAppendExecutionProvider_MIGraphX"
			                                        : "OrtSessionOptionsAppendExecutionProvider_ROCM";
			AppendFn fn = (AppendFn)dlsym (_handle, sym);
			if (!fn) {
				error = std::string ("this ONNX Runtime has no ") + device_name (d) + " support";
				return false;
			}
			return !failed (_api, fn (opts, 0), error);
		}
		case Device::OpenVINO: {
			char const* keys[] = { "device_type" };
			char const* vals[] = { "GPU" };
			return !failed (_api, _api->SessionOptionsAppendExecutionProvider (opts, "OpenVINO", keys, vals, 1), error);
		}
		default:
			return true;
	}
}

OrtSession*
Runtime::create_session (std::string const& model, Device d, OpenOptions const& oo, std::string& error)
{
	OrtSessionOptions* opts = 0;
	if (failed (_api, _api->CreateSessionOptions (&opts), error)) {
		return 0;
	}

	/* Graph optimisations off: constant folding makes some exported models
	 * (htdemucs with fp16 weights) need several GB of RAM just to load, and
	 * the gain in speed is small for these graphs. */
	std::string ignored;
	failed (_api, _api->SetSessionGraphOptimizationLevel (opts, oo.optimize ? ORT_ENABLE_BASIC : ORT_DISABLE_ALL), ignored);
	failed (_api, _api->SetIntraOpNumThreads (opts, 0), ignored); /* 0 = all physical cores */
	if (oo.low_memory) {
		/* the arena keeps every block it ever grew to: with the RoFormers'
		 * large activations that is several GB more than they need */
		failed (_api, _api->DisableCpuMemArena (opts), ignored);
		failed (_api, _api->DisableMemPattern (opts), ignored);
	}
	if (oo.custom_ops) {
		OrtCustomOpDomain* dom = custom_op_domain (_api, _info.api_version, error);
		if (!dom || failed (_api, _api->AddCustomOpDomain (opts, dom), error)) {
			_api->ReleaseSessionOptions (opts);
			return 0;
		}
	}

	OrtSession* session = 0;
	if (d == Device::CPU || append_provider (opts, d, error)) {
		if (failed (_api, _api->CreateSession (_env, model.c_str (), opts, &session), error)) {
			session = 0;
		}
	}
	_api->ReleaseSessionOptions (opts);
	return session;
}

std::shared_ptr<Session>
Runtime::open (std::string const& model, Device preferred, std::string& error, OpenOptions const& oo)
{
	if (!loaded ()) {
		error = info ().error;
		return std::shared_ptr<Session> ();
	}

	std::vector<Device> order;
	RuntimeInfo const   ri = info ();
	auto have = [&ri] (Device d) { return std::find (ri.devices.begin (), ri.devices.end (), d) != ri.devices.end (); };

	if (preferred == Device::Auto) {
		for (Device d : { Device::CUDA, Device::MIGraphX, Device::ROCm, Device::OpenVINO }) {
			if (have (d)) {
				order.push_back (d);
			}
		}
	} else if (preferred != Device::CPU) {
		order.push_back (preferred);
	}
	order.push_back (Device::CPU);

	std::shared_ptr<Session> s (new Session ());
	std::string              gpu_errors;

	for (Device d : order) {
		std::string err;
		OrtSession* os = create_session (model, d, oo, err);
		if (os) {
			s->_session = os;
			s->_device  = device_name (d);
			break;
		}
		if (d != Device::CPU) {
			gpu_errors += device_name (d) + ": " + err + "\n";
		} else {
			error = err;
		}
	}

	if (!s->_session) {
		if (!gpu_errors.empty ()) {
			error = gpu_errors + "CPU: " + error;
		}
		return std::shared_ptr<Session> ();
	}

	if (!gpu_errors.empty ()) {
		s->_fallback_reason = gpu_errors;
	}

	OrtAllocator* alloc = 0;
	std::string   ignored;
	if (!failed (_api, _api->GetAllocatorWithDefaultOptions (&alloc), ignored)) {
		size_t n = 0;
		_api->SessionGetInputCount (s->_session, &n);
		for (size_t i = 0; i < n; ++i) {
			char* name = 0;
			if (!failed (_api, _api->SessionGetInputName (s->_session, i, alloc, &name), ignored)) {
				s->_inputs.push_back (name);
				_api->AllocatorFree (alloc, name);
			}
		}
		_api->SessionGetOutputCount (s->_session, &n);
		for (size_t i = 0; i < n; ++i) {
			char* name = 0;
			if (!failed (_api, _api->SessionGetOutputName (s->_session, i, alloc, &name), ignored)) {
				s->_outputs.push_back (name);
				_api->AllocatorFree (alloc, name);
			}
		}
	}
	return s;
}

/* ****************************************************************************/

Session::~Session ()
{
	if (_session) {
		Runtime::instance ().api ()->ReleaseSession (_session);
	}
}

std::vector<int64_t>
Session::input_shape (size_t i) const
{
	OrtApi const*        api = Runtime::instance ().api ();
	std::vector<int64_t> shape;
	OrtTypeInfo*         ti = 0;
	std::string          ignored;
	if (failed (api, api->SessionGetInputTypeInfo (_session, i, &ti), ignored)) {
		return shape;
	}
	OrtTensorTypeAndShapeInfo const* tsi = 0;
	if (!failed (api, api->CastTypeInfoToTensorInfo (ti, &tsi), ignored) && tsi) {
		size_t n = 0;
		api->GetDimensionsCount (tsi, &n);
		shape.resize (n);
		api->GetDimensions (tsi, shape.data (), n);
	}
	api->ReleaseTypeInfo (ti);
	return shape;
}

bool
Session::run (std::string const& input, std::vector<int64_t> const& shape, float const* data,
              std::string const& output, std::vector<float>& out, std::vector<int64_t>& out_shape,
              std::string& error)
{
	Runtime&      rt  = Runtime::instance ();
	OrtApi const* api = rt.api ();

	size_t count = 1;
	for (int64_t d : shape) {
		count *= (size_t)d;
	}

	OrtValue* in = 0;
	if (failed (api, api->CreateTensorWithDataAsOrtValue (rt._cpu_memory, (void*)data, count * sizeof (float),
	                                                     shape.data (), shape.size (),
	                                                     ONNX_TENSOR_ELEMENT_DATA_TYPE_FLOAT, &in), error)) {
		return false;
	}

	char const* in_names[]  = { input.c_str () };
	char const* out_names[] = { output.c_str () };
	OrtValue*   result      = 0;

	bool const bad = failed (api, api->Run (_session, 0, in_names, (OrtValue const* const*)&in, 1, out_names, 1, &result), error);
	api->ReleaseValue (in);
	if (bad) {
		return false;
	}

	OrtTensorTypeAndShapeInfo* tsi = 0;
	if (failed (api, api->GetTensorTypeAndShape (result, &tsi), error)) {
		api->ReleaseValue (result);
		return false;
	}
	size_t n = 0;
	api->GetDimensionsCount (tsi, &n);
	out_shape.resize (n);
	api->GetDimensions (tsi, out_shape.data (), n);
	size_t elements = 0;
	api->GetTensorShapeElementCount (tsi, &elements);
	api->ReleaseTensorTypeAndShapeInfo (tsi);

	float* p = 0;
	if (failed (api, api->GetTensorMutableData (result, (void**)&p), error)) {
		api->ReleaseValue (result);
		return false;
	}
	out.assign (p, p + elements);
	api->ReleaseValue (result);
	return true;
}

bool
Session::run (std::vector<Tensor> const& inputs, std::vector<std::string> const& outputs,
              std::vector<TensorOut>& results, std::string& error)
{
	Runtime&      rt  = Runtime::instance ();
	OrtApi const* api = rt.api ();

	std::vector<OrtValue*>   in (inputs.size (), (OrtValue*)0);
	std::vector<char const*> in_names;
	std::vector<char const*> out_names;
	std::vector<OrtValue*>   out (outputs.size (), (OrtValue*)0);

	auto release = [&] () {
		for (OrtValue* v : in) {
			if (v) {
				api->ReleaseValue (v);
			}
		}
		for (OrtValue* v : out) {
			if (v) {
				api->ReleaseValue (v);
			}
		}
	};

	for (size_t i = 0; i < inputs.size (); ++i) {
		Tensor const& t     = inputs[i];
		size_t        count = 1;
		for (int64_t d : t.shape) {
			count *= (size_t)d;
		}
		bool const f = t.f32 != 0;
		if (!f && !t.i64) {
			error = "input '" + t.name + "' has no data";
			release ();
			return false;
		}
		if (failed (api, api->CreateTensorWithDataAsOrtValue (rt._cpu_memory, f ? (void*)t.f32 : (void*)t.i64,
		                                                     count * (f ? sizeof (float) : sizeof (int64_t)),
		                                                     t.shape.data (), t.shape.size (),
		                                                     f ? ONNX_TENSOR_ELEMENT_DATA_TYPE_FLOAT : ONNX_TENSOR_ELEMENT_DATA_TYPE_INT64,
		                                                     &in[i]), error)) {
			release ();
			return false;
		}
		in_names.push_back (t.name.c_str ());
	}
	for (auto const& o : outputs) {
		out_names.push_back (o.c_str ());
	}

	if (failed (api, api->Run (_session, 0, in_names.data (), (OrtValue const* const*)in.data (), in.size (),
	                           out_names.data (), out_names.size (), out.data ()), error)) {
		release ();
		return false;
	}

	results.assign (outputs.size (), TensorOut ());
	for (size_t i = 0; i < out.size (); ++i) {
		OrtTensorTypeAndShapeInfo* tsi = 0;
		if (failed (api, api->GetTensorTypeAndShape (out[i], &tsi), error)) {
			release ();
			return false;
		}
		size_t n = 0;
		api->GetDimensionsCount (tsi, &n);
		results[i].shape.resize (n);
		api->GetDimensions (tsi, results[i].shape.data (), n);
		size_t elements = 0;
		api->GetTensorShapeElementCount (tsi, &elements);
		ONNXTensorElementDataType type = ONNX_TENSOR_ELEMENT_DATA_TYPE_UNDEFINED;
		api->GetTensorElementType (tsi, &type);
		api->ReleaseTensorTypeAndShapeInfo (tsi);
		if (type != ONNX_TENSOR_ELEMENT_DATA_TYPE_FLOAT) {
			error = "output '" + outputs[i] + "' is not float32";
			release ();
			return false;
		}
		float* p = 0;
		if (failed (api, api->GetTensorMutableData (out[i], (void**)&p), error)) {
			release ();
			return false;
		}
		results[i].data.assign (p, p + elements);
	}
	release ();
	return true;
}

/* ****************************************************************************/

/* Official ONNX Runtime releases (MIT). The GPU build needs CUDA 12 and cuDNN 9. */
static char const* const official_version = "1.23.2";

std::string
Runtime::install_dir ()
{
	char const* xdg = getenv ("XDG_DATA_HOME");
	if (xdg && *xdg) {
		return (fs::path (xdg) / "artesa").string ();
	}
	return (fs::path (home ()) / ".local" / "share" / "artesa").string ();
}

std::string
Runtime::official_url (bool gpu)
{
	std::string const v = official_version;
#if defined(__aarch64__)
	std::string const arch = "aarch64";
	gpu = false; /* no official aarch64 GPU build */
#else
	std::string const arch = "x64";
#endif
	return "https://github.com/microsoft/onnxruntime/releases/download/v" + v + "/onnxruntime-linux-" + arch +
	       (gpu ? "-gpu-" : "-") + v + ".tgz";
}

namespace {
class DownloadProgress : public PBD::Progress
{
public:
	DownloadProgress (std::function<bool (double)> cb) : _cb (cb) {}
	bool stop () const { return cancelled (); }

private:
	void set_overall_progress (float p) {
		if (_cb && !_cb (p)) {
			cancel ();
		}
	}
	std::function<bool (double)> _cb;
};
} // namespace

bool
Runtime::download_official (bool gpu, std::function<bool (double)> progress, std::string& error)
{
	std::error_code ec;
	fs::create_directories (install_dir (), ec);
	if (ec) {
		error = "cannot create " + install_dir () + ": " + ec.message ();
		return false;
	}
	DownloadProgress   p (progress);
	PBD::FileArchive   ar (official_url (gpu), &p);
	if (ar.inflate (install_dir ()) != 0) {
		error = p.stop () ? std::string ("cancelled") : ("download or unpacking failed: " + official_url (gpu));
		return false;
	}
	return true;
}
