#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

using namespace pluss::tils;

int main() {
  OutputEngine out;
  // A Series already on the device is returned as it is.
  const pluss::Config cfg = pluss::Config{}.with_dtype(pluss::ScalarType::Float64).with_platform(pluss::pCUDA);
  const pluss::Series x = pluss::series::ones({3}, cfg);
  const pluss::Series y = x.to(pluss::pCUDA, 0);
  out.writeln("same device", y.device_index() == x.device_index());
}
