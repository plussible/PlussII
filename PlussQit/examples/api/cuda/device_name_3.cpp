#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

using namespace pluss::tils;

int main() {
  OutputEngine out;
  // A device that does not exist has an empty name.
  const std::string name = pluss::cuda::device_name(pluss::cuda::device_count());
  out.writeln("name empty", name.empty());
}
