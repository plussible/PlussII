#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

using namespace pluss::tils;

int main() {
  OutputEngine out;
  // A CUDA Series made on the default device is on device 0.
  const pluss::Config cfg = pluss::Config{}.with_dtype(pluss::ScalarType::Float64).with_platform(pluss::pCUDA);
  const pluss::Series x = pluss::series::ones({3}, cfg);
  out.writeln("device index", x.device_index());
}
