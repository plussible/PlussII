#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

using namespace pluss::tils;

int main() {
  OutputEngine out;
  if (pluss::cuda::device_count() < 2) {
    out.writeln("this example needs two GPUs");
    return 0;
  }
  // to moves a Series to another device, and a view shares the device of its values.
  const pluss::Config cfg = pluss::Config{}.with_dtype(pluss::ScalarType::Float64).with_platform(pluss::pCUDA);
  const pluss::Series x = pluss::series::ones({4}, cfg).to(pluss::pCUDA, 1);
  out.writeln("device index", x.device_index(), "view", x.slice(0, 1, 3).device_index());
}
