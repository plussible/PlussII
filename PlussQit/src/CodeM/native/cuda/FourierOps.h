#pragma once

#include "CodeM/core/SeriesSlim.h"

namespace pluss::codem::native::cuda {

// Whether cuFFT takes this: Float32, Float64, Complex64 or Complex128 data on the GPU, with cuFFT installed.
bool supports_fourier(const Series &input) noexcept;

// Discrete Fourier transform of every row of a contiguous [rows, length] Series. Forward is unscaled and inverse
// carries 1/length. With `one_sided` the input is real, the transform is forward, and only the first length / 2 + 1
// entries of each row are produced.
Series fourier_rows(const Series &input, bool forward, bool one_sided);

} // namespace pluss::codem::native::cuda
