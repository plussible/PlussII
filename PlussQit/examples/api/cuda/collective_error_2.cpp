#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

using namespace pluss::tils;

int main() {
  OutputEngine out;
  // One line that says what the machine can do, and why not when it cannot.
  out.writeln("collective:", pluss::cuda::collective_available() ? std::string("ready") : std::string(pluss::cuda::collective_error()));
}
