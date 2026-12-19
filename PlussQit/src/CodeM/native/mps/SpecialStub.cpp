#include "CodeM/native/mps/Special.h"

namespace pluss::codem::native::mps {

bool supports_special(Special) noexcept { return false; }

bool run_special(Special, const Series&, const Series&, double, Series&) { return false; }

} // namespace pluss::codem::native::mps
