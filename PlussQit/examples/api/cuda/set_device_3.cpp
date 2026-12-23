#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

using namespace pluss::tils;

int main() {
  OutputEngine out;
  if (pluss::cuda::device_count() < 2) {
    out.writeln("this example needs two GPUs");
    return 0;
  }
  // Work after set_device runs on the new device: a sum made there stays there.
  const pluss::Config cfg = pluss::Config{}.with_dtype(pluss::ScalarType::Float64).with_platform(pluss::pCUDA);
  (void)pluss::cuda::set_device(1);
  const pluss::Series x = pluss::series::ones({4}, cfg);
  const pluss::Series total = x.sum();
  out.writeln("sum", total.to(pluss::pCPU).item<double>(), "on device", total.device_index());
}
