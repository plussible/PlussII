#include "CodeM/native/mps/Decomp.h"

#include "CodeM/core/Errors.h"

namespace pluss::codem::native::mps {

bool supports_qr(const Series&) noexcept { return false; }
QrRaw qr_raw(const Series&, bool) { throw_error("mps::qr: Metal is unavailable on this platform"); }
bool supports_svd(const Series&) noexcept { return false; }
JacobiSvdRaw svd_raw(const Series&) { throw_error("mps::svd: Metal is unavailable on this platform"); }
bool supports_eigh(const Series&) noexcept { return false; }
EighRaw eigh_raw(const Series&) { throw_error("mps::eigh: Metal is unavailable on this platform"); }

} // namespace pluss::codem::native::mps
