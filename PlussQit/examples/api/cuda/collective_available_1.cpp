#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

using namespace pluss::tils;

int main() {
  OutputEngine out;
  // Whether the device collective library can be loaded on this machine.
  out.writeln("collective available", pluss::cuda::collective_available());
}
