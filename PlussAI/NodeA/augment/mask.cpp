#include "pluss/detail/portable_random.h"
#include "pluss/ai/audible/augment/mask.h"

#include "../core/waveform.h"

#include "pluss/tils/kit/rng_seed.h"

#include <random>
#include <vector>

namespace pluss::ai::audible {
namespace {

// Blanks one random band along `axis` (-2: frequency, -1: time).
[[nodiscard]] Series mask_(const Series& spectrogram, const MaskOptions& o, std::int64_t axis, const char* who) {
  PLUSS_CHECK(spectrogram.defined() && spectrogram.dim() >= 2,
              std::string(who) + ": expected [..., frequencies, frames].");
  const std::int64_t length = spectrogram.size(axis);
  PLUSS_CHECK(o.max_width >= 0 && o.max_width <= length,
              std::string(who) + ": max_width must be between 0 and " + std::to_string(length) + ".");
  if (o.max_width == 0) return spectrogram;

  // one draw for everything, or one for each matrix of a batch
  const std::int64_t matrices = o.each ? spectrogram.numel() / (spectrogram.size(-2) * spectrogram.size(-1)) : 1;
  std::mt19937_64 generator(::pluss::tils::seed_or_next(o.seed));
  std::vector<std::int64_t> starts(matrices), ends(matrices);
  for (std::int64_t i = 0; i < matrices; ++i) {
    const double width = ::pluss::detail::portable_unit(generator) * static_cast<double>(o.max_width);
    const double start = ::pluss::detail::portable_unit(generator) * (static_cast<double>(length) - width);
    starts[i] = static_cast<std::int64_t>(start);
    ends[i] = starts[i] + static_cast<std::int64_t>(width);
  }

  std::vector<std::int64_t> shape(spectrogram.dim(), 1);
  if (o.each) std::copy(spectrogram.sizes().begin(), spectrogram.sizes().end() - 2, shape.begin());
  const auto where = spectrogram.platform();
  const auto bound = [&](const std::vector<std::int64_t>& values) {
    return pluss::make_series(values, {matrices}, Config{}.with_dtype(ScalarType::Int64)).reshape(shape).to(where);
  };
  std::vector<std::int64_t> along(spectrogram.dim(), 1);
  along[along.size() + axis] = length;
  const Series position =
      pluss::series::arange(0.0, static_cast<double>(length), 1.0, ScalarType::Int64).reshape(along).to(where);
  const Series inside = position.ge(bound(starts)).logical_and(position.lt(bound(ends)));
  return spectrogram.masked_fill(inside, o.value);
}

}  // namespace

Series mask_frequency(const Series& spectrogram, const MaskOptions& options) {
  return mask_(spectrogram, options, -2, "audible::mask_frequency");
}

Series mask_time(const Series& spectrogram, const MaskOptions& options) {
  return mask_(spectrogram, options, -1, "audible::mask_time");
}

}  // namespace pluss::ai::audible
