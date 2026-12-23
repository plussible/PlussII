#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

using namespace pluss::tils;

int main() {
  OutputEngine out;
  if (pluss::cuda::device_count() < 2) {
    out.writeln("this example needs two GPUs");
    return 0;
  }
  // Guards nest, and each restores the device it found.
  const pluss::cuda::DeviceGuard outer(1);
  {
    const pluss::cuda::DeviceGuard inner(0);
    out.writeln("inner", pluss::cuda::current_device());
  }
  out.writeln("back in outer", pluss::cuda::current_device());
}
