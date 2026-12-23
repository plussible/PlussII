#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

using namespace pluss::tils;

int main() {
  OutputEngine out;
  // Asking for more devices than are free is an error that says how many are.
  try {
    (void)pluss::cuda::best_devices(pluss::cuda::device_count() + 1);
  } catch (const pluss::Error& e) {
    out.writeln(e.message());
  }
}
