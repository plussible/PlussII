#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

using namespace pluss::tils;

int main() {
  OutputEngine out;
  if (pluss::cuda::device_count() < 2) {
    out.writeln("this example needs two GPUs");
    return 0;
  }
  // Whether devices 0 and 1 can read each other's memory directly, which a copy between them needs.
  out.writeln("0 reaches 1", pluss::cuda::peer_access(0, 1), "1 reaches 0", pluss::cuda::peer_access(1, 0));
}
