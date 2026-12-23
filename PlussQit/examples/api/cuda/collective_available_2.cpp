#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

using namespace pluss::tils;

int main() {
  OutputEngine out;
  // Ask before choosing the all-reduce route in a program.
  if (pluss::cuda::collective_available()) out.writeln("all-reduce over the devices is possible");
  else out.writeln("copy over the peer link instead");
}
