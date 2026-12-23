#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

using namespace pluss::tils;

int main() {
  OutputEngine out;
  // It answers the same however often it is asked.
  const bool first = pluss::cuda::collective_available();
  const bool second = pluss::cuda::collective_available();
  out.writeln("same answer", first == second);
}
