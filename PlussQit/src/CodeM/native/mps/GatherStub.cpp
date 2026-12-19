#include "CodeM/native/mps/Gather.h"

#include "CodeM/core/Errors.h"

namespace pluss::codem::native::mps {

bool supports_gather(ScalarType, ScalarType) noexcept {
  return false;
}

void gather(const Series&, std::int64_t, const Series&, Series&) {
  throw_error("MPS gather backend is unavailable on this platform/build");
}

void flip(const Series&, std::int64_t, Series&) { throw_error("mps::flip: MPS backend unavailable"); }
bool supports_strided_copy(const Series&) noexcept { return false; }
void strided_copy(const Series&, Series&) { throw_error("mps::strided_copy: MPS backend unavailable"); }
void strided_place(const Series&, Series&) { throw_error("mps::strided_place: MPS backend unavailable"); }
void bitwise(const char*, const Series&, const Series&, Series&) { throw_error("mps::bitwise: MPS backend unavailable"); }
bool index_in_range(const Series&, std::int64_t) { throw_error("mps::index_in_range: MPS backend unavailable"); }
void fill(Series&, const void*) { throw_error("mps::fill: MPS backend unavailable"); }
void ramp(Series&, float, float) { throw_error("mps::ramp: MPS backend unavailable"); }
void ramp(Series&, std::int64_t, std::int64_t) { throw_error("mps::ramp: MPS backend unavailable"); }

} // namespace pluss::codem::native::mps
