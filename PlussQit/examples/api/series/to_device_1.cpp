#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

using namespace pluss::tils;

int main() {
  OutputEngine out;
  if (pluss::cuda::device_count() < 2) {
    out.writeln("this example needs two GPUs");
    return 0;
  }
  // From the CPU to device 1.
  const pluss::Series x = pluss::make_series({1.0, 2.0, 3.0});
  const pluss::Series y = x.to(pluss::pCUDA, 1);
  out.writeln("cuda", y.is_cuda(), "device", y.device_index());
}
