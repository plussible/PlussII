#include "CodeM/native/mps/Fourier.h"

#include "CodeM/core/Errors.h"

namespace pluss::codem::native::mps {

bool supports_fourier(const Series &) noexcept { return false; }

Series fourier_rows(const Series &, bool, bool) {
  throw_error("MPS Fourier backend is unavailable on this platform/build");
}

} // namespace pluss::codem::native::mps
