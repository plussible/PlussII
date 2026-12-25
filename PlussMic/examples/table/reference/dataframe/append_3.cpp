#include <pluss/pluss.h>
#include <pluss/tils.h>

using pluss::table::DataFrame;
using pluss::table::Shelf;

int main() {
  pluss::tils::OutputEngine out;
  // The frames hold the same feature names but a different number of them.
  try {
    const DataFrame wide({{"order", Shelf(pluss::make_series({1.0}))}, {"total", Shelf(pluss::make_series({10.0}))}});
    const DataFrame narrow({{"order", Shelf(pluss::make_series({2.0}))}});
    wide.append(narrow);
  } catch (const pluss::Error& e) {
    out.writeln(e.message());
  }
  return 0;
}
