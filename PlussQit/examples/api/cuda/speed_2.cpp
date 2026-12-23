#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

using namespace pluss::tils;

int main() {
  OutputEngine out;
  // The measurement is kept: asking again gives the same number.
  const double first = pluss::cuda::speed(0);
  const double second = pluss::cuda::speed(0);
  out.writeln("same number", first == second);
}
