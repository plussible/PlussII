#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

using namespace pluss::tils;

int main() {
  OutputEngine out;
  // A device that does not exist is refused, and the current device stays.
  const bool ok = pluss::cuda::set_device(pluss::cuda::device_count());
  out.writeln("set", ok, "current device", pluss::cuda::current_device());
}
