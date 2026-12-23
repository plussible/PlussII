#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

using namespace pluss::tils;

int main() {
  OutputEngine out;
  // The reason is what a program shows its user before falling back.
  if (!pluss::cuda::collective_available()) out.writeln("falling back:", pluss::cuda::collective_error());
  else out.writeln("no fallback needed");
}
