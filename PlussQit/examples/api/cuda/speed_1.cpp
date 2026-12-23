#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

using namespace pluss::tils;

int main() {
  OutputEngine out;
  // A device that works multiplies matrices at a positive speed.
  out.writeln("speed is positive", pluss::cuda::speed(0) > 0.0);
}
