#pragma once

#include "CodeM/core/SeriesSlim.h"

namespace pluss::codem::native::mps {

bool supports_gather(ScalarType input_dt, ScalarType index_dt) noexcept;
void gather(const Series& input, std::int64_t dim, const Series& index, Series& out);
// `out` becomes `input` (contiguous, same shape) reversed along `dim`, for elements of 1, 2, 4 or 8 bytes.
void flip(const Series& input, std::int64_t dim, Series& out);
// Whether strided_copy takes `input`: elements of 1, 2, 4 or 8 bytes, rank up to 8, no negative strides, not empty.
bool supports_strided_copy(const Series& input) noexcept;
// `out` (contiguous, same shape and type, other storage) becomes `input`, whose strides may be anything, zero included.
void strided_copy(const Series& input, Series& out);
// Writes `input` (contiguous, one value per element of `out`, same type) into `out`, whose strides may be anything but
// negative and whose elements must not repeat.
void strided_place(const Series& input, Series& out);
// Every element of the contiguous `out` set to the one element `value` points at (out's itemsize bytes).
void fill(Series& out, const void* value);
// Whether every int64 index of `index` lies in [-size, size); decided on the GPU, one number read back.
// out = a OP b over contiguous int64 values; op is "bitand", "bitor", "bitxor", or "bitnot" (b ignored).
void bitwise(const char* op, const Series& a, const Series& b, Series& out);
bool index_in_range(const Series& index, std::int64_t size);
// out[i] = start + i * step: a Float32 `out` for the first, an Int64 `out` for the second.
void ramp(Series& out, float start, float step);
void ramp(Series& out, std::int64_t start, std::int64_t step);

} // namespace pluss::codem::native::mps
