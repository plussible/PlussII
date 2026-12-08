#include "axis_pass.h"

#if !defined(__APPLE__)

#include <pluss/exception.h>

namespace pluss::ai::detail::plane::mps {

template <class W>
void weigh(const ::pluss::Series&, ::pluss::Series&, Axis, const Taps<W>&, int) {
  PLUSS_FAIL("pluss::ai: MPS exists on Apple platforms only");
}

template void weigh<float>(const ::pluss::Series&, ::pluss::Series&, Axis, const Taps<float>&, int);
template void weigh<double>(const ::pluss::Series&, ::pluss::Series&, Axis, const Taps<double>&, int);
template void weigh<std::int16_t>(const ::pluss::Series&, ::pluss::Series&, Axis, const Taps<std::int16_t>&, int);

void copy(const ::pluss::Series&, ::pluss::Series&, Axis, const Taps<float>&, const std::byte*) {
  PLUSS_FAIL("pluss::ai: MPS exists on Apple platforms only");
}

void max(const ::pluss::Series&, ::pluss::Series&, ::pluss::Series&, Axis, const Taps<float>&) {
  PLUSS_FAIL("pluss::ai: MPS exists on Apple platforms only");
}

void collect(const ::pluss::Series&, const ::pluss::Series&, ::pluss::Series&, Axis, const Taps<float>&) {
  PLUSS_FAIL("pluss::ai: MPS exists on Apple platforms only");
}

void weigh_window(const ::pluss::Series&, ::pluss::Series&, std::int64_t, std::int64_t, const Taps<float>&,
                  const Taps<float>&, bool) {
  PLUSS_FAIL("pluss::ai: MPS exists on Apple platforms only");
}

void max_window(const ::pluss::Series&, ::pluss::Series&, ::pluss::Series&, std::int64_t, std::int64_t,
                const Taps<float>&, const Taps<float>&, bool) {
  PLUSS_FAIL("pluss::ai: MPS exists on Apple platforms only");
}

void collect_window(const ::pluss::Series&, const ::pluss::Series&, ::pluss::Series&, std::int64_t, std::int64_t,
                    const Taps<float>&, const Taps<float>&) {
  PLUSS_FAIL("pluss::ai: MPS exists on Apple platforms only");
}

void copy_window(const ::pluss::Series&, ::pluss::Series&, std::int64_t, std::int64_t, const Taps<float>&,
                 const Taps<float>&, const std::byte*) {
  PLUSS_FAIL("pluss::ai: MPS exists on Apple platforms only");
}

}  // namespace pluss::ai::detail::plane::mps

#endif
