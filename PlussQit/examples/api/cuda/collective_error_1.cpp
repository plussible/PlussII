#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

using namespace pluss::tils;

int main() {
  OutputEngine out;
  // When the library loads there is nothing to report: the text is empty.
  out.writeln("available", pluss::cuda::collective_available());
  out.writeln("error text empty", std::string(pluss::cuda::collective_error()).empty());
}
