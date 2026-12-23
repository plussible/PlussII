#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

using namespace pluss::tils;

int main() {
  OutputEngine out;
  // Every device has some memory free when nothing else runs on it.
  bool all = true;
  for (std::int32_t d = 0; d < pluss::cuda::device_count(); ++d) all = all && pluss::cuda::free_memory(d) > 0;
  out.writeln("every device has memory free", all);
}
