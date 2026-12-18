/*
 * Copyright (C) 2026 Artesa
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version.
 */

#pragma once

#include <cstdint>
#include <functional>
#include <memory>
#include <mutex>
#include <string>
#include <vector>

#include "ai/visibility.h"

struct OrtApi;
struct OrtEnv;
struct OrtSession;
struct OrtMemoryInfo;

namespace ArtesaAI {

/** Where inference runs. Auto = the best GPU the loaded ONNX Runtime can
 * use, otherwise the CPU. A GPU that fails to initialise always falls
 * back to the CPU. */
enum class Device {
	Auto,
	CPU,
	CUDA,     ///< NVIDIA
	MIGraphX, ///< AMD (current)
	ROCm,     ///< AMD (ONNX Runtime <= 1.22)
	OpenVINO, ///< Intel GPU
};

LIBARTESA_AI_API std::string device_name (Device);
LIBARTESA_AI_API Device      device_from_name (std::string const&);
LIBARTESA_AI_API std::vector<Device> all_devices ();

struct LIBARTESA_AI_API RuntimeInfo {
	RuntimeInfo () : loaded (false), api_version (0) {}

	bool                     loaded;
	std::string              library;     ///< path of libonnxruntime that was loaded
	std::string              version;     ///< e.g. "1.32.0"
	int                      api_version; ///< C API version in use
	std::vector<std::string> providers;   ///< execution providers the library was built with
	std::vector<Device>      devices;     ///< devices Artesa can use with it (always includes CPU)
	std::string              error;       ///< why loading failed
	std::vector<std::string> searched;    ///< candidates that were tried
};

class Runtime;

/** How to open a model. */
struct LIBARTESA_AI_API OpenOptions {
	OpenOptions () : optimize (false), custom_ops (false), low_memory (false) {}
	bool optimize;   ///< ONNX Runtime's basic graph optimisations (off: see runtime.cc)
	bool custom_ops; ///< register Artesa's custom operators (ArtesaSelectiveScan)
	bool low_memory; ///< no CPU memory arena nor memory pattern: large models need GBs less
};

/** An input of Session::run with several tensors: float32 or int64 data,
 * not owned (it must outlive the call). Exactly one of f32 / i64 is set. */
struct LIBARTESA_AI_API Tensor {
	Tensor () : f32 (0), i64 (0) {}
	Tensor (std::string const& n, std::vector<int64_t> const& s, float const* d) : name (n), shape (s), f32 (d), i64 (0) {}
	Tensor (std::string const& n, std::vector<int64_t> const& s, int64_t const* d) : name (n), shape (s), f32 (0), i64 (d) {}
	std::string          name;
	std::vector<int64_t> shape;
	float const*         f32;
	int64_t const*       i64;
};

/** A float output of Session::run with several tensors. */
struct LIBARTESA_AI_API TensorOut {
	std::vector<float>   data;
	std::vector<int64_t> shape;
};

/** One loaded model. Thread-safe for run(). */
class LIBARTESA_AI_API Session
{
public:
	~Session ();

	/** Execution provider actually used, e.g. "CUDA" or "CPU". */
	std::string device () const { return _device; }
	/** Set when a requested GPU could not be used. */
	std::string fallback_reason () const { return _fallback_reason; }

	std::vector<std::string> input_names () const { return _inputs; }
	std::vector<std::string> output_names () const { return _outputs; }
	std::vector<int64_t>     input_shape (size_t i) const;

	/** Run a model with one float input and one float output. */
	bool run (std::string const& input, std::vector<int64_t> const& shape, float const* data,
	          std::string const& output, std::vector<float>& out, std::vector<int64_t>& out_shape,
	          std::string& error);

	/** Run a model with several inputs (float32 or int64) and float32 outputs. */
	bool run (std::vector<Tensor> const& inputs, std::vector<std::string> const& outputs,
	          std::vector<TensorOut>& results, std::string& error);

private:
	friend class Runtime;
	Session () : _session (0) {}

	OrtSession*              _session;
	std::string              _device;
	std::string              _fallback_reason;
	std::vector<std::string> _inputs;
	std::vector<std::string> _outputs;
};

/** ONNX Runtime, loaded at run time (dlopen): Artesa builds and runs without
 * it, and uses whatever build the user has, CPU-only or with GPU support.
 * Shared by all AI features. */
class LIBARTESA_AI_API Runtime
{
public:
	static Runtime& instance ();

	/** Load libonnxruntime. @param configured file or folder from the
	 * preferences ("" = search). Does nothing if already loaded. */
	bool load (std::string const& configured = "");
	bool loaded () const;
	RuntimeInfo info () const;

	/** Libraries that would be tried, best first. */
	static std::vector<std::string> candidates (std::string const& configured);

	/** Folder where Artesa unpacks official ONNX Runtime releases
	 * (~/.local/share/artesa). */
	static std::string install_dir ();
	/** Official release Artesa can download (CPU, or NVIDIA CUDA 12). */
	static std::string official_url (bool gpu);
	/** Download and unpack an official release into install_dir().
	 * Blocking; progress 0..1, return false to cancel. */
	static bool download_official (bool gpu, std::function<bool (double)> progress, std::string& error);

	/** Load a model on the preferred device (falls back to the CPU). */
	std::shared_ptr<Session> open (std::string const& model_path, Device preferred, std::string& error,
	                               OpenOptions const& = OpenOptions ());

	OrtApi const* api () const { return _api; }

private:
	Runtime ();
	bool try_library (std::string const& path, std::string& error);
	bool append_provider (void* options, Device, std::string& error);
	OrtSession* create_session (std::string const& model, Device, OpenOptions const&, std::string& error);

	mutable std::mutex _lock;
	void*              _handle;
	OrtApi const*      _api;
	OrtEnv*            _env;
	OrtMemoryInfo*     _cpu_memory;
	RuntimeInfo        _info;

	friend class Session;
};

} // namespace ArtesaAI
