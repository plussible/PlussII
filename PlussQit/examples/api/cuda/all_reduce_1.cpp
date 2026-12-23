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
  // Two devices each hold a vector; afterwards both hold the sum.
  const pluss::Config cfg = pluss::Config{}.with_dtype(pluss::ScalarType::Float64).with_platform(pluss::pCUDA);
  std::vector<pluss::Series> parts;
  for (std::int32_t d = 0; d < 2; ++d) {
    const pluss::cuda::DeviceGuard guard(d);
    parts.push_back(pluss::series::full({3}, d + 1.0, cfg));
  }
  pluss::cuda::all_reduce(parts);
  for (std::int32_t d = 0; d < 2; ++d) {
    const pluss::cuda::DeviceGuard guard(d);
    out.writeln("device", d, "holds", parts[d].to(pluss::pCPU).items<double>().front());
  }
}
