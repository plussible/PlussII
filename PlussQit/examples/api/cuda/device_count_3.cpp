#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

using namespace pluss::tils;

int main() {
  OutputEngine out;
  // A device number outside the range is an error where it is used.
  const pluss::Config cfg = pluss::Config{}.with_dtype(pluss::ScalarType::Float64).with_platform(pluss::pCUDA);
  const pluss::Series x = pluss::series::ones({3}, cfg);
  try {
    (void)x.to(pluss::pCUDA, pluss::cuda::device_count());
  } catch (const pluss::Error& e) {
    out.writeln(e.message());
  }
}
