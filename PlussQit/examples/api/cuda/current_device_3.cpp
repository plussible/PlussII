#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

using namespace pluss::tils;

int main() {
  OutputEngine out;
  if (pluss::cuda::device_count() < 2) {
    out.writeln("this example needs two GPUs");
    return 0;
  }
  // A DeviceGuard changes it for a scope and restores it.
  out.writeln("before", pluss::cuda::current_device());
  {
    const pluss::cuda::DeviceGuard guard(1);
    out.writeln("inside", pluss::cuda::current_device());
  }
  out.writeln("after", pluss::cuda::current_device());
}
