#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

using namespace pluss::tils;

int main() {
  OutputEngine out;
  // How many devices this machine offers; indices run from 0 to one less.
  const std::int32_t count = pluss::cuda::device_count();
  out.writeln("devices", count, "highest index", count - 1);
}
