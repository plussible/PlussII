#include "pluss/ai/audible/filters/lfilter.h"

#include "../core/waveform.h"

#include <vector>

namespace pluss::ai::audible {
namespace {

// x delayed by `by` samples, silence coming in.
[[nodiscard]] Series delayed_(const Series& x, std::int64_t by) {
  std::vector<std::int64_t> shape(x.sizes().begin(), x.sizes().end());
  shape.back() = by;
  const Series quiet = pluss::series::zeros(shape, Config{}.with_dtype(x.scalar_type()).with_platform(x.platform()));
  return quiet.unite({x.slice(-1, 0, x.size(-1) - by)}, x.dim() - 1, true);
}

// taps[0] x[t] + taps[1] x[t - step] + taps[2] x[t - 2 step] + ...
[[nodiscard]] Series spread_(const Series& x, const std::vector<double>& taps, std::int64_t step) {
  Series out = x * taps[0];
  for (std::size_t i = 1; i < taps.size(); ++i) {
    const std::int64_t by = static_cast<std::int64_t>(i) * step;
    if (by >= x.size(-1)) break;
    if (taps[i] != 0.0) out = out + delayed_(x, by) * taps[i];
  }
  return out;
}

// Divides by the polynomial 1 + p[1] z^-1 + ... Multiplying top and bottom by P(-z) leaves a polynomial in z^-2 below,
// then in z^-4, and so on (Graeffe's iteration). Once its delays reach past the end of the signal it is just 1, so
// log2(samples) passes over the signal give the recursion's result exactly.
[[nodiscard]] Series divide_(Series x, std::vector<double> p) {
  const std::size_t order = p.size() - 1;
  for (std::int64_t step = 1; step < x.size(-1); step *= 2) {
    std::vector<double> mirrored = p;
    for (std::size_t i = 1; i <= order; i += 2) mirrored[i] = -mirrored[i];
    x = spread_(x, mirrored, step);
    std::vector<double> product(2 * order + 1, 0.0);
    for (std::size_t i = 0; i <= order; ++i) {
      for (std::size_t j = 0; j <= order; ++j) product[i + j] += p[i] * mirrored[j];
    }
    for (std::size_t i = 0; i <= order; ++i) p[i] = product[2 * i];  // the odd powers cancel
  }
  return x;
}

}  // namespace

Series lfilter(const Series& waveform, ::pluss::RangeView<double> a, ::pluss::RangeView<double> b, bool clip) {
  const ScalarType type = detail::working_type(waveform, "audible::lfilter");
  PLUSS_CHECK(a.size() == b.size() && a.size() > 0 && a[0] != 0.0,
              "audible::lfilter: a and b must have the same, non-zero length, and a[0] must not be 0.");
  std::vector<double> below(a.begin(), a.end()), above(b.begin(), b.end());
  const double lead = below.front();
  for (double& v : below) v /= lead;
  for (double& v : above) v /= lead;
  Series out = divide_(spread_(waveform.to(type), above, 1), below);
  if (clip) out = out.clamp(-1.0, 1.0);
  return out.to(result_type(waveform.scalar_type(), type));
}

}  // namespace pluss::ai::audible
