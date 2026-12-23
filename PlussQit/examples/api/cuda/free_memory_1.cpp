#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

using namespace pluss::tils;

int main() {
  OutputEngine out;
  // The free memory of a device is never more than its total.
  out.writeln("free is at most total", pluss::cuda::free_memory(0) <= pluss::cuda::total_memory(0));
}
