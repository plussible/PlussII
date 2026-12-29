#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

#include <limits>

int main() {
  using namespace pluss::table;
  pluss::tils::OutputEngine out;
  try {
    out.writeln(DataFrame().sigmoid());
  } catch (const pluss::Error& e) {
    out.writeln(e.message());
  }
  return 0;
}
