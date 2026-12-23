#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>
#include <vector>

using namespace pluss::tils;

int main() {
  OutputEngine out;
  if (pluss::cuda::device_count() < 2) {
    out.writeln("this example needs two GPUs");
    return 0;
  }
  // Two parts on one device are an error: each needs a device of its own.
  const pluss::Config cfg = pluss::Config{}.with_dtype(pluss::ScalarType::Float64).with_platform(pluss::pCUDA);
  std::vector<pluss::Series> parts{pluss::series::ones({2}, cfg), pluss::series::ones({2}, cfg)};
  try {
    pluss::cuda::all_reduce(parts);
  } catch (const pluss::Error& e) {
    out.writeln(e.message());
  }
}
