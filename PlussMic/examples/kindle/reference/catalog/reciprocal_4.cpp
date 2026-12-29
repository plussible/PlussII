#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

#include <limits>

int main() {
  using pluss::kindle::Catalog;
  using pluss::kindle::Stream;
  pluss::tils::OutputEngine out;
  try {
    out.writeln(Catalog().reciprocal());
  } catch (const pluss::Error& e) {
    out.writeln(e.message());
  }
  return 0;
}
