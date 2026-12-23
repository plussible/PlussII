#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

using namespace pluss::tils;

int main() {
  OutputEngine out;
  // A device that does not exist has no speed.
  out.writeln("speed of a missing device", pluss::cuda::speed(pluss::cuda::device_count()));
}
