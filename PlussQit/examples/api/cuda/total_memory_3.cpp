#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

using namespace pluss::tils;

int main() {
  OutputEngine out;
  // A device that does not exist has none.
  out.writeln("total bytes of a missing device", pluss::cuda::total_memory(pluss::cuda::device_count()));
}
