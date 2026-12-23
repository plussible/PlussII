#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

using namespace pluss::tils;

int main() {
  OutputEngine out;
  // A device has memory.
  out.writeln("device 0 has memory", pluss::cuda::total_memory(0) > 0);
}
