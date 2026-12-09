// Every audio operation on the GPU against the CPU. Run on CUDA with PLUSS_CUDA_ALLOW_CPU_BRIDGE=0 and
// PLUSS_CUDA_FORBID_CPU_MATERIALIZATION=1, so that an operation which leaves the GPU fails; the reads the library
// allows itself (a length, a text) pass, as does the probe reading answers back.
#include <pluss/ai/ice/audible.h>
#include <pluss/pluss.h>

#include <cstdlib>
#include <functional>
#include <iostream>
#include <string>

namespace audible = pluss::ai::audible;
namespace models = pluss::ai::ice::models;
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

int failed = 0, ran = 0;

using Op = std::function<Series(const Series&)>;

// `same` compares values with the CPU's; off for operations that draw random numbers.
void check(const std::string& name, const Op& op, const Series& x, pluss::Platform gpu, bool same = true) {
  ++ran;
  std::string problem;
  try {
    const Series out = op(x.to(gpu));
    if (out.platform() != gpu) problem = "result left the GPU";
    if (same && problem.empty()) {
      const Series expected = op(x);
      const ReadBack reading;
      if (out.sizes() != expected.sizes()) {
        problem = "shape differs from the CPU's";
      } else if (out.numel() > 0) {
        const Series got = out.to(pluss::pCPU).to(ScalarType::Float64);
        const Series want = expected.to(ScalarType::Float64);
        const double scale = std::max(1.0, want.abs().max().item<double>());
        const double gap = (got - want).abs().max().item<double>() / scale;
        if (!(gap < 2e-3)) problem = "differs from the CPU by " + std::to_string(gap);
      }
    }
  } catch (const pluss::Error& e) {
    problem = std::string(e.message()).substr(0, 150);
  }
  if (!problem.empty()) ++failed;
  std::cout << name << " | " << (problem.empty() ? "OK" : "FAIL " + problem) << "\n";
}

}  // namespace

int main(int argc, char** argv) {
  const pluss::Platform gpu =
      argc > 1 && std::string(argv[1]) == "mps" ? pluss::Platform::MPS : pluss::Platform::CUDA;
  const auto rate = std::int64_t{8000};
  const Series wave = pluss::series::randn({2, 8000}, ScalarType::Float32, 1) * 0.1;
  const Series other = pluss::series::randn({2, 8000}, ScalarType::Float32, 2) * 0.1;
  const audible::SpectrogramOptions s{.n_fft = 256};
  const Series spec = audible::spectrogram(wave, s);

  const auto one = [&](const std::string& name, const Op& op, bool same = true) { check(name, op, wave, gpu, same); };
  one("spectrogram", [&](const Series& x) { return audible::spectrogram(x, s); });
  one("mel_spectrogram", [&](const Series& x) { return audible::mel_spectrogram(x, rate, s, {.n_mels = 40}); });
  one("mfcc", [&](const Series& x) { return audible::mfcc(x, rate, {.n_mfcc = 13}, s, {.n_mels = 40}); });
  one("lfcc", [&](const Series& x) { return audible::lfcc(x, rate, {.n_lfcc = 13, .n_filters = 40}, s); });
  one("deltas", [&](const Series& x) { return audible::deltas(x); });
  one("detect_pitch", [&](const Series& x) { return audible::detect_pitch(x, rate); });
  one("loudness", [&](const Series& x) { return audible::loudness(x, rate); });
  one("trim_silence", [&](const Series& x) { return audible::trim_silence(x, rate); });
  one("resample", [&](const Series& x) { return audible::resample(x, rate, 11025); });
  one("speed", [&](const Series& x) { return audible::speed(x, rate, 1.25); });
  one("pitch_shift", [&](const Series& x) { return audible::pitch_shift(x, rate, 3); });
  one("mulaw", [&](const Series& x) { return audible::mulaw_decode(audible::mulaw_encode(x)); });
  one("lowpass", [&](const Series& x) { return audible::lowpass(x, rate, 900.0); });
  one("highpass", [&](const Series& x) { return audible::highpass(x, rate, 200.0); });
  one("treble", [&](const Series& x) { return audible::treble(x, rate, 4.0); });
  one("preemphasis", [&](const Series& x) { return audible::preemphasis(x); });
  one("gain", [&](const Series& x) { return audible::gain(x, -3.0); });
  one("fade", [&](const Series& x) { return audible::fade(x, {.in_samples = 100, .out_samples = 200}); });
  one("add_noise", [&](const Series& x) { return audible::add_noise(x, other.to(x.platform()), 10.0); });
  one("fft_convolve", [&](const Series& x) { return audible::fft_convolve(x, other.slice(1, 0, 200).to(x.platform())); });
  one("snr", [&](const Series& x) { return audible::snr(x, other.to(x.platform())); });
  one("si_sdr", [&](const Series& x) { return audible::si_sdr(x, other.to(x.platform())); });
  check("to_db", [&](const Series& x) { return audible::to_db(x, 2.0, 1.0, 1e-10, 80.0); }, spec, gpu);
  check("inverse_spectrogram",
        [&](const Series& x) {
          return audible::inverse_spectrogram(audible::spectrogram(x, {.n_fft = 256, .power = std::nullopt}), s);
        },
        wave, gpu);
  check("griffin_lim", [&](const Series& x) { return audible::griffin_lim(x, s, {.iterations = 4}); }, spec, gpu, false);
  check("inverse_mel",
        [&](const Series& x) { return audible::inverse_mel(x, spec.size(-2), rate, {.n_mels = 40}); },
        audible::mel_spectrogram(wave, rate, s, {.n_mels = 40}), gpu);
  check("time_stretch",
        [&](const Series& x) {
          return audible::time_stretch(audible::spectrogram(x, {.n_fft = 256, .power = std::nullopt}), 1.2, 128).abs();
        },
        wave, gpu);
  check("mask_frequency", [&](const Series& x) { return audible::mask_frequency(x, {.max_width = 8}); }, spec, gpu, false);
  check("mask_time", [&](const Series& x) { return audible::mask_time(x, {.max_width = 8}); }, spec, gpu, false);

  const models::FrontEndOptions front{.sample_rate = rate, .n_fft = 256, .hop_length = 128, .n_mels = 32};
  check("front_end", [&](const Series& x) { return models::front_end(x, front); }, wave, gpu);
  check("classifier forward and backward",
        [&](const Series& x) {
          models::AudioClassifier model({.classes = 3, .front = front});
          model.to(x.platform());
          const Series out = model.forward(x);
          out.sum().reverse();
          return out;
        },
        wave, gpu, false);
  check("recognizer, CTC loss and backward",
        [&](const Series& x) {
          models::SpeechRecognizer model({.front = front, .hidden = 16, .layers = 2});
          model.to(x.platform());
          const Series out = model.forward(x);
          const auto whole = pluss::Config{}.with_dtype(ScalarType::Int64).with_platform(x.platform());
          const Series targets = pluss::series::arange(1, 7, whole).reshape({2, 3});
          const Series heard = pluss::series::full({2}, out.size(1), whole);
          const Series wanted = pluss::series::full({2}, 3, whole);
          const Series loss = pluss::nn::losses::CTC(out.log_softmax(2).transpose(0, 1), targets, heard, wanted);
          loss.reverse();
          return loss;
        },
        wave, gpu, false);
  check("ctc_decode",
        [&](const Series& x) {
          const auto said = audible::ctc_decode(x.unsqueeze(2).expand({2, 8000, 3}));
          return said.size() == 2 ? x : x.slice(1, 0, 1);
        },
        wave, gpu);

  std::cout << "audio probe: " << failed << " of " << ran << " failed\n";
  return failed == 0 ? 0 : 1;
}
