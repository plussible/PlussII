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
  // Float32 sums the same way.
  const pluss::Config cfg = pluss::Config{}.with_dtype(pluss::ScalarType::Float32).with_platform(pluss::pCUDA);
  std::vector<pluss::Series> parts;
  for (std::int32_t d = 0; d < 2; ++d) {
    const pluss::cuda::DeviceGuard guard(d);
    parts.push_back(pluss::series::full({4}, 0.5 * (d + 1), cfg));
  }
  pluss::cuda::all_reduce(parts);
  out.writeln("sum", parts[0].to(pluss::pCPU).items<double>().front());
}
