#pragma once

#include "CodeM/core/SeriesSlim.h"

namespace pluss::codem::native::mps {

bool supports_cast(ScalarType src, ScalarType dst) noexcept;
void cast(const Series& in, Series& out);
// out[i] = (real[i], imag[i]): contiguous Float32 parts into contiguous Complex64.
void join_complex(const Series& real, const Series& imag, Series& out);

} // namespace pluss::codem::native::mps
