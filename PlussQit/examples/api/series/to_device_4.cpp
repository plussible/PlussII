#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

using namespace pluss::tils;

int main() {
  OutputEngine out;
  // A device number with any platform but CUDA is an error.
  const pluss::Series x = pluss::make_series({1.0, 2.0});
  try {
    (void)x.to(pluss::pCPU, 1);
  } catch (const pluss::Error& e) {
    out.writeln(e.message());
  }
}
