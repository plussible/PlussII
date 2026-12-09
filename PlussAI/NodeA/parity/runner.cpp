// The NodeA operations run_parity.py compares with torchaudio.

#include <pluss/nn.h>
#include <pluss/ai/audible.h>

#include "tools/parity/runner.h"

namespace {

namespace audible = pluss::ai::audible;
using parity::integer;
using parity::Settings;

audible::SpectrogramOptions spectrum_of(const Settings& s) {
  audible::SpectrogramOptions o;
  o.n_fft = integer(s, "n_fft");
  o.win_length = integer(s, "win");
  o.hop_length = integer(s, "hop");
  o.pad = integer(s, "pad");
  o.window = s.at("window") == "hamming" ? audible::Window::Hamming : audible::Window::Hann;
  const double power = std::stod(s.at("power"));
  o.power = power > 0 ? std::optional<double>(power) : std::nullopt;
  o.normalize = s.at("norm") == "window"  ? audible::Normalize::Window
                : s.at("norm") == "frame" ? audible::Normalize::Frame
                                          : audible::Normalize::None;
  o.center = s.at("center") == "1";
  o.edges = s.at("edges") == "constant" ? audible::EdgeMode::Zero : audible::EdgeMode::Reflect;
  return o;
}

audible::MelOptions mel_of(const Settings& s) {
  audible::MelOptions o;
  o.n_mels = integer(s, "n_mels");
  o.f_min = std::stod(s.at("f_min"));
  o.f_max = std::stod(s.at("f_max"));
  o.scale = s.at("scale") == "slaney" ? audible::MelScale::Slaney : audible::MelScale::Htk;
  o.norm = s.at("mel_norm") == "slaney" ? audible::MelNorm::Slaney : audible::MelNorm::None;
  return o;
}

pluss::Series run(const std::string& op, const Settings& s, const pluss::Series& x) {
  if (op == "spectrogram") return audible::spectrogram(x, spectrum_of(s));
  if (op == "mel_filters") {
    return audible::mel_filters(integer(s, "n_freqs"), integer(s, "rate"), mel_of(s),
                                pluss::Config{}.with_dtype(x.scalar_type()).with_platform(x.platform()));
  }
  if (op == "mel_spectrogram") return audible::mel_spectrogram(x, integer(s, "rate"), spectrum_of(s), mel_of(s));
  if (op == "mfcc") {
    audible::MfccOptions o;
    o.n_mfcc = integer(s, "n_mfcc");
    o.log_mels = s.at("log_mels") == "1";
    o.ortho = s.at("ortho") == "1";
    return audible::mfcc(x, integer(s, "rate"), o, spectrum_of(s), mel_of(s));
  }
  if (op == "to_db") {
    const double top = std::stod(s.at("top"));
    return audible::to_db(x, std::stod(s.at("power")), 1.0, 1e-10, top >= 0 ? std::optional<double>(top) : std::nullopt);
  }
  if (op == "resample") {
    audible::ResampleOptions o;
    o.filter_width = integer(s, "width");
    o.rolloff = std::stod(s.at("rolloff"));
    return audible::resample(x, integer(s, "from"), integer(s, "to"), o);
  }
  if (op == "inverse_spectrogram") {  // the complex input arrives as [..., 2]
    const auto spectrum = pluss::series::complex(
        x.select(-1, 0).contiguous(), x.select(-1, 1).contiguous(),
        x.scalar_type() == pluss::ScalarType::Float32 ? pluss::ScalarType::Complex64 : pluss::ScalarType::Complex128);
    return audible::inverse_spectrogram(spectrum, spectrum_of(s), integer(s, "length"));
  }
  if (op == "griffin_lim") {
    audible::GriffinLimOptions o;
    o.iterations = integer(s, "iterations");
    o.momentum = std::stod(s.at("momentum"));
    o.random_start = false;
    o.length = integer(s, "length");
    return audible::griffin_lim(x, spectrum_of(s), o);
  }
  if (op == "inverse_mel") return audible::inverse_mel(x, integer(s, "n_freqs"), integer(s, "rate"), mel_of(s));
  if (op == "gain") return audible::gain(x, std::stod(s.at("db")));
  if (op == "fade") {
    const std::string& name = s.at("shape");
    const audible::FadeShape shape = name == "exponential"    ? audible::FadeShape::Exponential
                                     : name == "logarithmic"  ? audible::FadeShape::Logarithmic
                                     : name == "quarter_sine" ? audible::FadeShape::QuarterSine
                                     : name == "half_sine"    ? audible::FadeShape::HalfSine
                                                              : audible::FadeShape::Linear;
    return audible::fade(x, {integer(s, "in_samples"), integer(s, "out_samples"), shape});
  }
  if (op == "add_noise") {  // the first row of the input is the signal, the second the noise
    return audible::add_noise(x.select(0, 0), x.select(0, 1), std::stod(s.at("snr")));
  }
  if (op == "fft_convolve") {  // the last `taps` samples of the input are the response
    const std::int64_t taps = integer(s, "taps");
    const std::string& mode = s.at("mode");
    return audible::fft_convolve(x.slice(-1, 0, x.size(-1) - taps), x.slice(-1, x.size(-1) - taps, x.size(-1)),
                                 mode == "same"    ? audible::ConvolveMode::Same
                                 : mode == "valid" ? audible::ConvolveMode::Valid
                                                   : audible::ConvolveMode::Full);
  }
  if (op == "speed") return audible::speed(x, integer(s, "rate"), std::stod(s.at("factor")));
  if (op == "time_stretch") {  // complex in and out, as [..., 2]
    const auto spectrum = pluss::series::complex(
        x.select(-1, 0).contiguous(), x.select(-1, 1).contiguous(),
        x.scalar_type() == pluss::ScalarType::Float32 ? pluss::ScalarType::Complex64 : pluss::ScalarType::Complex128);
    const auto out = audible::time_stretch(spectrum, std::stod(s.at("factor")), integer(s, "hop"));
    return out.real().unsqueeze(-1).unite({out.imag().unsqueeze(-1)}, out.dim(), true);
  }
  if (op == "pitch_shift") return audible::pitch_shift(x, integer(s, "rate"), integer(s, "steps"));
  if (op == "lfilter") {
    const std::int64_t rate = integer(s, "rate");
    const std::string& kind = s.at("kind");
    const double f = std::stod(s.at("f"));
    if (kind == "lowpass") return audible::lowpass(x, rate, f);
    if (kind == "highpass") return audible::highpass(x, rate, f);
    if (kind == "bandpass") return audible::bandpass(x, rate, f);
    if (kind == "bandreject") return audible::bandreject(x, rate, f);
    if (kind == "treble") return audible::treble(x, rate, 4.0, f);
    if (kind == "bass") return audible::bass(x, rate, -6.0, f);
    if (kind == "deemphasis") return audible::deemphasis(x);
    if (kind == "preemphasis") return audible::preemphasis(x);
    if (kind == "sixth") {
      return audible::lfilter(x, {1.0, -2.1, 2.4, -1.7, 0.8, -0.25, 0.04}, {0.1, 0.2, 0.0, -0.1, 0.05, 0.0, 0.02}, true);
    }
    throw std::runtime_error("unknown filter " + kind);
  }
  if (op == "deltas") return audible::deltas(x, integer(s, "window"));
  if (op == "lfcc") {
    audible::LfccOptions o;
    o.log_linear = s.at("log") == "1";
    return audible::lfcc(x, integer(s, "rate"), o);
  }
  if (op == "detect_pitch") return audible::detect_pitch(x, integer(s, "rate"));
  if (op == "loudness") return audible::loudness(x, integer(s, "rate"));
  if (op == "mulaw_encode") return audible::mulaw_encode(x);
  if (op == "mulaw_decode") return audible::mulaw_decode(x, 256, pluss::ScalarType::Float32);
  if (op == "snr") return audible::snr(x.select(0, 0), x.select(0, 1));  // rows: estimate, truth
  if (op == "si_sdr") return audible::si_sdr(x.select(0, 0), x.select(0, 1));
  if (op == "trim_silence") {
    audible::VoiceOptions o;
    o.lead_time = std::stod(s.at("lead"));
    return audible::trim_silence(x, integer(s, "rate"), o);
  }
  if (op == "ctc") {
    // x: logits [frames, N, classes]; targets as rows "1.2.3_4.5.0", lengths as "9.7"
    const auto numbers = [](const std::string& text, char between) {
      std::vector<std::int64_t> out;
      std::stringstream stream(text);
      for (std::string part; std::getline(stream, part, between);) out.push_back(std::stoll(part));
      return out;
    };
    std::vector<std::int64_t> flat;
    std::stringstream rows(s.at("targets"));
    for (std::string row; std::getline(rows, row, '_');) {
      for (const std::int64_t v : numbers(row, '.')) flat.push_back(v);
    }
    const std::int64_t n = x.size(1);
    const auto put = [&](const std::vector<std::int64_t>& v, std::vector<std::int64_t> shape) {
      return pluss::make_series(v, shape).to(x.platform());
    };
    return pluss::nn::losses::CTC(x.log_softmax(2), put(flat, {n, static_cast<std::int64_t>(flat.size()) / n}),
                                  put(numbers(s.at("heard"), '.'), {n}), put(numbers(s.at("wanted"), '.'), {n}),
                                  {.zero_infinity = s.at("zero") == "1"});
  }
  if (op == "load") return audible::load(s.at("path"), s.at("normalize") == "1").waveform;
  if (op == "save") {  // written by us, read back by us: the values must survive
    audible::save(s.at("path"), x, 16000);
    return audible::load(s.at("path"), false).waveform;
  }
  throw std::runtime_error("unknown operation " + op);
}

}  // namespace

int main(int argc, char** argv) { return parity::run_cases(argc, argv, run); }
