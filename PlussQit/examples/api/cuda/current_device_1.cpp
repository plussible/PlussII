#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

using namespace pluss::tils;

int main() {
  OutputEngine out;
  // A new thread computes on device 0 until it is told otherwise.
  out.writeln("current device", pluss::cuda::current_device());
}
