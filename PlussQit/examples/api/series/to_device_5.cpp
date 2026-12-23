#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

using namespace pluss::tils;

int main() {
  OutputEngine out;
  if (pluss::cuda::device_count() < 2) {
    out.writeln("this example needs two GPUs");
    return 0;
  }
  // Mixing two devices in one operation is an error; nothing is copied behind the caller's back.
  const pluss::Config cfg = pluss::Config{}.with_dtype(pluss::ScalarType::Float64).with_platform(pluss::pCUDA);
  const pluss::Series a = pluss::series::ones({3}, cfg);
  const pluss::Series b = a.to(pluss::pCUDA, 1);
  try {
    (void)a.add(b);
  } catch (const pluss::Error& e) {
    out.writeln(e.message());
  }
}
