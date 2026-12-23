#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

using namespace pluss::tils;

int main() {
  OutputEngine out;
  // The best free device.
  const auto best = pluss::cuda::best_devices(1);
  out.writeln("one device", best.size(), "valid", best[0] >= 0 && best[0] < pluss::cuda::device_count());
}
