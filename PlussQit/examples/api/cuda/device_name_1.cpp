#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

using namespace pluss::tils;

int main() {
  OutputEngine out;
  // The name of device 0.
  out.writeln(pluss::cuda::device_name(0));
}
