#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

using namespace pluss::tils;

int main() {
  OutputEngine out;
  if (pluss::cuda::device_count() < 2) {
    out.writeln("this example needs two GPUs");
    return 0;
  }
  // Make device 1 the thread's device.
  const bool ok = pluss::cuda::set_device(1);
  out.writeln("set", ok, "current device", pluss::cuda::current_device());
}
