#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

using namespace pluss::tils;

int main() {
  OutputEngine out;
  // A device always reaches itself.
  out.writeln("device 0 reaches device 0", pluss::cuda::peer_access(0, 0));
}
