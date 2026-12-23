#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

using namespace pluss::tils;

int main() {
  OutputEngine out;
  // The names of all devices, which are usually the same model.
  for (std::int32_t d = 0; d < pluss::cuda::device_count(); ++d) out.writeln(d, pluss::cuda::device_name(d));
}
