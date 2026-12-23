#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

using namespace pluss::tils;

int main() {
  OutputEngine out;
  if (pluss::cuda::device_count() < 2) {
    out.writeln("this example needs two GPUs");
    return 0;
  }
  // Work inside the guard runs on its device; the previous device returns when the guard ends.
  const pluss::Config cfg = pluss::Config{}.with_dtype(pluss::ScalarType::Float64).with_platform(pluss::pCUDA);
  const pluss::cuda::DeviceGuard guard(1);
  const pluss::Series x = pluss::series::ones({3}, cfg);
  out.writeln("series on device", x.device_index(), "current", pluss::cuda::current_device());
}
