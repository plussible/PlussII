#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

using namespace pluss::tils;

int main() {
  OutputEngine out;
  // Every device by index and name.
  for (std::int32_t d = 0; d < pluss::cuda::device_count(); ++d) out.writeln("device", d, pluss::cuda::device_name(d));
}
