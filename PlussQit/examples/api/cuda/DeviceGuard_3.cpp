#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

using namespace pluss::tils;

int main() {
  OutputEngine out;
  if (pluss::cuda::device_count() < 2) {
    out.writeln("this example needs two GPUs");
    return 0;
  }
  // A Series of one device is used inside a guard for that device; outside it the call is an error.
  const pluss::Config cfg = pluss::Config{}.with_dtype(pluss::ScalarType::Float64).with_platform(pluss::pCUDA);
  pluss::Series x = pluss::series::ones({3}, cfg);
  {
    const pluss::cuda::DeviceGuard guard(1);
    x = pluss::series::ones({3}, cfg);
  }
  try {
    (void)x.add(x);
  } catch (const pluss::Error& e) {
    out.writeln(e.message());
  }
}
