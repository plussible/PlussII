#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

using namespace pluss::tils;

int main() {
  OutputEngine out;
  // Device 0 is the one the library reports as its primary device.
  out.writeln("same as the primary device", pluss::cuda::total_memory(0) == pluss::cuda::primary_global_memory_bytes());
}
