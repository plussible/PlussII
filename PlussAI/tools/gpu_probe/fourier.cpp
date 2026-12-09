// Every Series Fourier transform on the GPU against the CPU: lengths with and without small factors, several axes,
// every normalisation, and the gradients. On CUDA run it with PLUSS_CUDA_ALLOW_CPU_BRIDGE=0 and
// PLUSS_CUDA_FORBID_CPU_MATERIALIZATION=1, so a transform that leaves the GPU fails.
#include <pluss/core.h>

#include <cstdlib>
#include <functional>
#include <iostream>
#include <map>
#include <string>
#include <vector>

using pluss::ScalarType;
using pluss::Series;

namespace {

struct ReadBack {
  static constexpr const char* kName = "PLUSS_CUDA_FORBID_CPU_MATERIALIZATION";
  const char* held = std::getenv(kName);
  const std::string value = held ? held : "";
  ReadBack() { unsetenv(kName); }
  ~ReadBack() { if (!value.empty()) setenv(kName, value.c_str(), 1); }
};

struct Tally {
  int checked = 0, failed = 0;
  double worst = 0;
};
std::map<std::string, Tally> tallies;
int shown = 0;

double gap(const Series& got, const Series& expected) {
  const ReadBack reading;
  const Series g = got.to(pluss::pCPU).to(expected.scalar_type());
  const double scale = std::max(1.0, expected.abs().max().to(ScalarType::Float64).item<double>());
  return (g - expected).abs().max().to(ScalarType::Float64).item<double>() / scale;
}

using Op = std::function<Series(const Series&)>;

// randn() draws real numbers only; a complex draw is two of them.
Series noise(const std::vector<std::int64_t>& shape, ScalarType type, std::uint64_t seed) {
  if (type != ScalarType::Complex64 && type != ScalarType::Complex128) return pluss::series::randn(shape, type, seed);
  const ScalarType part = type == ScalarType::Complex64 ? ScalarType::Float32 : ScalarType::Float64;
  return pluss::series::complex(pluss::series::randn(shape, part, seed), pluss::series::randn(shape, part, seed + 1000),
                                type);
}

void check(const std::string& group, const std::string& what, const Op& op, const Series& x, pluss::Platform gpu) {
  const bool wide = x.scalar_type() == ScalarType::Float64 || x.scalar_type() == ScalarType::Complex128;
  const double tolerance = wide ? 1e-11 : 5e-5;
  Tally& tally = tallies[group];
  ++tally.checked;
  std::string problem;
  try {
    Series on_cpu = x.clone();
    on_cpu.tracks_slope_(true);
    const Series expected = op(on_cpu);
    // a fixed weighting of the output, so the gradient is that of a real number
    const Series weight = noise({expected.sizes().begin(), expected.sizes().end()}, expected.scalar_type(), 11);
    (expected * weight).sum().abs().reverse();
    const Series expected_gradient = on_cpu.sensitivity();

    Series on_gpu = x.to(gpu);
    on_gpu.tracks_slope_(true);
    const Series out = op(on_gpu);
    if (out.platform() != gpu) problem = "result left the GPU";
    const double value_gap = gap(out.detach(), expected.detach());
    (out * weight.to(gpu)).sum().abs().reverse();
    const double gradient_gap = gap(on_gpu.sensitivity(), expected_gradient);
    tally.worst = std::max({tally.worst, value_gap, gradient_gap});
    if (value_gap > tolerance) problem = "values differ by " + std::to_string(value_gap);
    if (gradient_gap > tolerance * 20) problem = "gradient differs by " + std::to_string(gradient_gap);
  } catch (const pluss::Error& e) {
    problem = std::string(e.message()).substr(0, 200);
  }
  if (!problem.empty()) {
    ++tally.failed;
    if (++shown <= 20) std::cout << "  " << group << " " << what << ": " << problem << "\n";
  }
}

}  // namespace

int main(int argc, char** argv) {
  const std::string device = argc > 1 ? argv[1] : "cuda";
  const pluss::Platform gpu = device == "mps" ? pluss::pMPS : pluss::Platform::CUDA;
  std::vector<ScalarType> reals = {ScalarType::Float32};
  if (device != "mps") reals.push_back(ScalarType::Float64);

  for (const ScalarType type : reals) {
    const ScalarType complex = type == ScalarType::Float32 ? ScalarType::Complex64 : ScalarType::Complex128;
    const std::string name = type == ScalarType::Float32 ? "f32" : "f64";
    for (const std::int64_t n : {1, 2, 8, 15, 17, 97, 400, 512, 1000, 1009}) {
      const Series x = pluss::series::randn({3, n}, type, 7);
      const Series z = noise({3, n}, complex, 8);
      const std::string at = name + " n=" + std::to_string(n);
      for (const std::string norm : {"backward", "ortho", "forward"}) {
        const std::string what = at + " " + norm;
        check("rfft", what, [&](const Series& v) { return v.rfft(-1, -1, norm); }, x, gpu);
        check("fft", what, [&](const Series& v) { return v.fft(-1, -1, norm); }, z, gpu);
        check("fft_real", what, [&](const Series& v) { return v.fft(-1, -1, norm); }, x, gpu);
        check("ifft", what, [&](const Series& v) { return v.ifft(-1, -1, norm); }, z, gpu);
        if (n > 1) {
          check("irfft", what, [&](const Series& v) { return v.irfft(n, -1, norm); },
                noise({3, n / 2 + 1}, complex, 9), gpu);
        }
      }
    }
    const Series cube = pluss::series::randn({4, 30, 5}, type, 13);
    for (const std::int64_t dim : {0, 1, 2}) {
      const std::string what = name + " dim=" + std::to_string(dim);
      check("rfft_axis", what, [&](const Series& v) { return v.rfft(-1, dim, "backward"); }, cube, gpu);
      check("rfft_axis", what + " padded", [&](const Series& v) { return v.rfft(64, dim, "backward"); }, cube, gpu);
      check("rfft_axis", what + " cut", [&](const Series& v) { return v.rfft(3, dim, "backward"); }, cube, gpu);
    }
    // a view that starts part of the way into its buffer
    const Series long_row = pluss::series::randn({5, 300}, type, 17);
    check("view", name, [](const Series& v) { return v.slice(0, 2, 4).slice(1, 7, 263).rfft(-1, -1, "backward"); },
          long_row, gpu);
    check("stft", name,
          [&](const Series& v) {
            const Series window = pluss::series::randn({64}, type, 19).to(v.platform());
            return v.stft(64, 16, 64, window, true, "reflect", false, true, true);
          },
          pluss::series::randn({2, 1000}, type, 23), gpu);
  }
  for (const auto& [group, t] : tallies) {
    std::cout << group << " " << (t.checked - t.failed) << "/" << t.checked << " worst gap " << t.worst << "\n";
  }
}
