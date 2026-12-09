#include "pluss/ai/audible/synthesis/griffin_lim.h"

#include "../core/framing.h"

#include "pluss/tils/kit/rng_seed.h"

namespace pluss::ai::audible {
namespace {

// Keeps a silent bin from dividing by zero when its phase is taken.
constexpr double kPhaseFloor = 1e-16;

}  // namespace

Series griffin_lim(const Series& spectrogram, const SpectrogramOptions& o, const GriffinLimOptions& search) {
  const ScalarType type = detail::working_type(spectrogram, "audible::griffin_lim");
  PLUSS_CHECK(spectrogram.dim() >= 2, "audible::griffin_lim: expected [..., n_fft / 2 + 1, frames].");
  PLUSS_CHECK(o.power && *o.power > 0, "audible::griffin_lim: options.power must say what the values are (2 for "
                                       "energy, 1 for magnitude); a complex spectrum goes to inverse_spectrogram().");
  PLUSS_CHECK(o.pad == 0 && o.normalize == Normalize::None && o.center,
              "audible::griffin_lim: the spectrogram must be made without padding or normalisation, with centred "
              "frames.");
  PLUSS_CHECK(search.momentum >= 0 && search.momentum < 1 && search.iterations >= 0,
              "audible::griffin_lim: needs momentum in [0, 1) and iterations >= 0.");
  const auto [window_length, hop, window] =
      detail::framing_of(o, type, spectrogram.platform(), "audible::griffin_lim");

  const Series magnitude =
      spectrogram.to(type).reshape({-1, spectrogram.size(-2), spectrogram.size(-1)}).pow(1.0 / *o.power);
  const std::vector<std::int64_t> shape(magnitude.sizes().begin(), magnitude.sizes().end());
  const auto where = magnitude.platform();
  const auto uniform = [&](std::uint64_t seed) { return pluss::series::rand(shape, type, seed).to(where); };
  const Series ones = pluss::series::ones(shape, Config{}.with_dtype(type).with_platform(where));
  const ScalarType complex = type == ScalarType::Float32 ? ScalarType::Complex64 : ScalarType::Complex128;
  const std::uint64_t seed = search.random_start ? ::pluss::tils::seed_or_next(search.seed) : 0;
  Series angles = search.random_start
                      ? pluss::series::complex(uniform(seed), uniform(seed + 1), complex)
                      : pluss::series::complex(ones, ones * 0.0, complex);

  // while searching, the signal keeps the length the frames imply; a requested length applies to the result only
  const auto invert = [&](const Series& phases, std::int64_t length = -1) {
    return (phases * magnitude).istft(o.n_fft, hop, window_length, window, true, false, true, length);
  };
  const double momentum = search.momentum / (1.0 + search.momentum);
  Series previous = pluss::series::undefined();
  for (std::int64_t i = 0; i < search.iterations; ++i) {
    const Series rebuilt =
        invert(angles).stft(o.n_fft, hop, window_length, window, true, "reflect", false, true, true);
    angles = previous.defined() && momentum > 0 ? rebuilt - previous * momentum : rebuilt;
    angles = angles / (angles.abs() + kPhaseFloor);
    previous = rebuilt;
  }
  const Series wave = invert(angles, search.length);
  return wave.reshape(detail::shaped_like(spectrogram, 2, {wave.size(-1)})).to(result_type(spectrogram.scalar_type(), type));
}

}  // namespace pluss::ai::audible
