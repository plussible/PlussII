// The CUDA toolkit and cuDNN of the machine pluss runs on: where nvcc is, what a C++ file needs to include their
// headers, and what a program needs to link. Neither is part of a download; both are looked for when something needs
// them.
//
//   nvcc     PLUSS_NVCC, else <CUDA_HOME | CUDA_PATH | CUDA_ROOT>/bin/nvcc, else nvcc on PATH, else /usr/local/cuda
//   cuDNN    <PLUSS_CUDNN_ROOT | CUDNN_ROOT | CUDNN_PATH | CUDNN_HOME>, else a folder of CPATH that has cudnn.h, else /usr
//
// libcudnn itself is not linked: PlussII opens it when a program first needs it, so programs only record its folder.
#pragma once

#include <cstdlib>
#include <filesystem>
#include <optional>
#include <string>
#include <system_error>
#include <vector>

namespace pluss_cli::toolkit {

namespace fs = std::filesystem;

struct Cuda {
  std::string nvcc;
  std::string include;  // where the C++ compiler finds the headers (empty: it already does); nvcc finds its own
  std::vector<std::string> link;
};

struct Cudnn {
  std::string include;  // for either compiler (empty: they already search it)
  std::vector<std::string> link;
};

inline std::string variable(const char* name) {
  const char* value = std::getenv(name);
  return value == nullptr ? std::string() : std::string(value);
}

inline std::vector<fs::path> folders_in(const char* name) {
  std::vector<fs::path> out;
  const std::string value = variable(name);
  for (std::size_t start = 0; start < value.size();) {
    std::size_t end = value.find(':', start);
    if (end == std::string::npos) end = value.size();
    if (end > start) out.emplace_back(value.substr(start, end - start));
    start = end + 1;
  }
  return out;
}

inline bool is_file(const fs::path& path) {
  std::error_code ec;
  return fs::is_regular_file(path, ec);
}

// The first of the folders a Linux library is installed in below `root` that holds `name`.
inline std::optional<fs::path> library_folder(const fs::path& root, const std::string& name) {
#if defined(__aarch64__)
  const char* const machine = "aarch64";
#else
  const char* const machine = "x86_64";
#endif
  for (const fs::path& folder : {root / "lib64", root / "targets" / (std::string(machine) + "-linux") / "lib",
                                 root / "lib" / (std::string(machine) + "-linux-gnu"), root / "lib"}) {
    if (is_file(folder / name)) return folder;
  }
  return std::nullopt;
}

inline std::optional<Cuda> find_cuda(std::string& why) {
#if defined(_WIN32) || defined(__APPLE__)
  // A stand-in compiler may be named to try the build's steps; otherwise there is no CUDA to build with here.
  if (variable("PLUSS_NVCC").empty()) {
    why = "CUDA builds are made on Linux";
    return std::nullopt;
  }
#endif
  std::error_code ec;
  fs::path nvcc = variable("PLUSS_NVCC");
  for (const char* name : {"CUDA_HOME", "CUDA_PATH", "CUDA_ROOT"}) {
    if (nvcc.empty() && !variable(name).empty() && is_file(fs::path(variable(name)) / "bin" / "nvcc")) nvcc = fs::path(variable(name)) / "bin" / "nvcc";
  }
  if (nvcc.empty()) {
    for (const auto& folder : folders_in("PATH")) {
      if (is_file(folder / "nvcc")) {
        nvcc = folder / "nvcc";
        break;
      }
    }
  }
  if (nvcc.empty() && is_file("/usr/local/cuda/bin/nvcc")) nvcc = "/usr/local/cuda/bin/nvcc";
  if (nvcc.empty() || !is_file(nvcc)) {
    why = "the CUDA compiler (nvcc) was not found; put it on PATH or set CUDA_HOME to the toolkit's folder";
    return std::nullopt;
  }
  const fs::path real = fs::canonical(nvcc, ec);
  const fs::path root = (ec ? nvcc : real).parent_path().parent_path();
  const auto runtime = library_folder(root, "libcudart.so");
  if (!runtime) {
    why = "libcudart.so was not found under " + root.string() + " (the folder of " + nvcc.string() + ")";
    return std::nullopt;
  }
  Cuda cuda;
  cuda.nvcc = nvcc.string();
  // A distribution's own toolkit has its headers in /usr/include, which the compiler searches without being told.
  if (root != "/usr" && is_file(root / "include" / "cuda_runtime_api.h")) cuda.include = (root / "include").string();
  cuda.link = {(*runtime / "libcudart.so").string(), "-ldl", "-pthread", "-Wl,-rpath," + runtime->string()};
#if defined(__linux__)
  cuda.link.insert(cuda.link.begin() + 2, "-lrt");
#endif
  return cuda;
}

inline std::optional<Cudnn> find_cudnn(std::string& why) {
  fs::path include, root;
  for (const char* name : {"PLUSS_CUDNN_ROOT", "CUDNN_ROOT", "CUDNN_PATH", "CUDNN_HOME"}) {
    if (include.empty() && !variable(name).empty() && is_file(fs::path(variable(name)) / "include" / "cudnn.h")) {
      root = variable(name);
      include = root / "include";
    }
  }
  if (include.empty()) {
    for (const auto& folder : folders_in("CPATH")) {
      if (is_file(folder / "cudnn.h")) {
        include = folder;
        root = folder.parent_path();
        break;
      }
    }
  }
  if (include.empty() && is_file("/usr/include/cudnn.h")) root = "/usr", include = "/usr/include";
#if defined(__x86_64__)
  if (include.empty() && is_file("/usr/include/x86_64-linux-gnu/cudnn.h")) root = "/usr", include = "/usr/include/x86_64-linux-gnu";
#endif
  if (include.empty()) {
    why = "cuDNN (cudnn.h) was not found; set CUDNN_ROOT to its folder";
    return std::nullopt;
  }
  Cudnn cudnn;
  if (include != "/usr/include") cudnn.include = include.string();
  if (const auto libraries = library_folder(root, "libcudnn.so"); libraries && root != "/usr") {
    cudnn.link = {"-Wl,-rpath," + libraries->string()};
  }
  return cudnn;
}

}  // namespace pluss_cli::toolkit
