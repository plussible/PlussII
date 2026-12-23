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
  // Each part keeps its own device and shape.
  const pluss::Config cfg = pluss::Config{}.with_dtype(pluss::ScalarType::Float64).with_platform(pluss::pCUDA);
  std::vector<pluss::Series> parts;
  for (std::int32_t d = 0; d < 2; ++d) {
    const pluss::cuda::DeviceGuard guard(d);
    parts.push_back(pluss::series::ones({2, 3}, cfg));
  }
  pluss::cuda::all_reduce(parts);
  out.writeln("devices", parts[0].device_index(), parts[1].device_index(), "shape", parts[0].sizes()[0], parts[0].sizes()[1]);
}
