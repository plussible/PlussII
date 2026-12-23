#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

using namespace pluss::tils;

int main() {
  OutputEngine out;
  if (pluss::cuda::device_count() < 2) {
    out.writeln("this example needs two GPUs");
    return 0;
  }
  // set_device changes it for this thread, and new Series are made there.
  const pluss::Config cfg = pluss::Config{}.with_dtype(pluss::ScalarType::Float64).with_platform(pluss::pCUDA);
  (void)pluss::cuda::set_device(1);
  const pluss::Series x = pluss::series::ones({3}, cfg);
  out.writeln("current device", pluss::cuda::current_device(), "series on device", x.device_index());
}
