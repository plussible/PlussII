#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

using namespace pluss::tils;

int main() {
  OutputEngine out;
  // A CPU Series is on no CUDA device.
  const pluss::Series x = pluss::series::ones({3});
  out.writeln("device index", x.device_index());
}
