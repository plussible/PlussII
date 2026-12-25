#include <pluss/pluss.h>
#include <pluss/tils.h>

using pluss::table::DataFrame;
using pluss::table::Shelf;

int main() {
  pluss::tils::OutputEngine out;
  // The same number of features, but one name is not in the other frame.
  try {
    const DataFrame first({{"order", Shelf(pluss::make_series({1.0}))}, {"total", Shelf(pluss::make_series({10.0}))}});
    const DataFrame second({{"order", Shelf(pluss::make_series({2.0}))}, {"amount", Shelf(pluss::make_series({5.0}))}});
    first.append(second);
  } catch (const pluss::Error& e) {
    out.writeln(e.message());
  }
  return 0;
}
