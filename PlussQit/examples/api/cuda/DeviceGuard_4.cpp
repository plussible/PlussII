#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

using namespace pluss::tils;

int main() {
  OutputEngine out;
  // A device that does not exist is an error.
  try {
    const pluss::cuda::DeviceGuard guard(pluss::cuda::device_count());
  } catch (const pluss::Error& e) {
    out.writeln(e.message());
  }
}
