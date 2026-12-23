#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

using namespace pluss::tils;

int main() {
  OutputEngine out;
  if (pluss::cuda::device_count() < 2) {
    out.writeln("this example needs two GPUs");
    return 0;
  }
  // The two best devices are different, and a Series is made on each.
  const pluss::Config cfg = pluss::Config{}.with_dtype(pluss::ScalarType::Float64).with_platform(pluss::pCUDA);
  const auto best = pluss::cuda::best_devices(2);
  for (const std::int32_t d : best) {
    const pluss::cuda::DeviceGuard guard(d);
    out.writeln("series made on the chosen device", pluss::series::ones({3}, cfg).device_index() == d);
  }
  out.writeln("distinct", best[0] != best[1]);
}
