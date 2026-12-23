#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

using namespace pluss::tils;

int main() {
  OutputEngine out;
  // A device number outside the range reaches nothing.
  out.writeln("reaches device out of range", pluss::cuda::peer_access(0, pluss::cuda::device_count()));
}
