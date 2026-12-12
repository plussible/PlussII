// Writes audio answers to a folder so that two machines, or a CPU and a GPU, can be compared afterwards:
//   audio_dump <cpu|mps|cuda> <folder>
// The signal is a formula, not random numbers, so every machine starts from the same samples.
#include <pluss/ai/ice/audible.h>
#include <pluss/pluss.h>

#include <cmath>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>

namespace audible = pluss::ai::audible;
using pluss::ScalarType;
using pluss::Series;

namespace {

void dump(const std::string& folder, const std::string& name, const Series& x) {
  const Series flat = x.to(pluss::pCPU, ScalarType::Float64).contiguous().reshape({x.numel()});
  const auto values = flat.host<double>();
  std::ofstream(folder + "/" + name + ".bin", std::ios::binary)
      .write(reinterpret_cast<const char*>(values.data()), static_cast<std::streamsize>(values.size() * sizeof(double)));
}

Series signal(ScalarType type) {
  std::vector<double> v(16000);
  for (std::size_t i = 0; i < v.size(); ++i) {
    const double t = static_cast<double>(i) / 8000.0;
    // two tones, a chirp, and a short silence, so that some bins hold next to nothing
    double s = 0.5 * std::sin(2 * M_PI * 440 * t) + 0.2 * std::sin(2 * M_PI * (200 + 150 * t) * t);
    if (i > 6000 && i < 7500) s = 0.0;
    v[i] = s;
  }
  return pluss::make_series(v, std::vector<std::int64_t>{1, 16000}).to(pluss::pCPU, type);
}

}  // namespace

int main(int argc, char** argv) {
  const std::string target = argc > 1 ? argv[1] : "cpu";
  const std::string folder = argc > 2 ? argv[2] : ".";
  const pluss::Platform where = target == "cuda" ? pluss::Platform::CUDA : target == "mps" ? pluss::Platform::MPS : pluss::pCPU;
  const audible::SpectrogramOptions power{.n_fft = 256};
  const audible::SpectrogramOptions complex_options{.n_fft = 256, .power = std::nullopt};
  for (const auto [tag, type] : {std::pair{"f32", ScalarType::Float32}, std::pair{"f64", ScalarType::Float64}}) {
    if (where == pluss::Platform::MPS && type == ScalarType::Float64) continue;
    const Series x = signal(type).to(where);
    dump(folder, std::string("spectrogram_") + tag, audible::spectrogram(x, power));
    const Series c = audible::spectrogram(x, complex_options);
    dump(folder, std::string("stretch_abs_") + tag, audible::time_stretch(c, 1.2, 128).abs());
    const Series st = audible::time_stretch(c, 1.2, 128);
    dump(folder, std::string("stretch_re_") + tag, st.real());
    dump(folder, std::string("stretch_im_") + tag, st.imag());
    dump(folder, std::string("spectrum_abs_") + tag, c.abs());
  }
  std::cout << "dumped " << target << "\n";
}
