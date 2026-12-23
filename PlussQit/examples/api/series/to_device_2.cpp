#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

using namespace pluss::tils;

int main() {
  OutputEngine out;
  if (pluss::cuda::device_count() < 2) {
    out.writeln("this example needs two GPUs");
    return 0;
  }
  // From one device to another, and back: the values are unchanged.
  const pluss::Config cfg = pluss::Config{}.with_dtype(pluss::ScalarType::Float64).with_platform(pluss::pCUDA);
  const pluss::Series x = pluss::series::randn({5}, cfg, 3ULL);
  const pluss::Series there = x.to(pluss::pCUDA, 1);
  const pluss::Series back = there.to(pluss::pCUDA, 0);
  out.writeln("device", there.device_index(), "then", back.device_index(), "largest difference", x.sub(back).abs().max().to(pluss::pCPU).item<double>());
}
