#include <pluss/pluss.h>
#include <pluss/tils.h>

using pluss::table::DataFrame;
using pluss::table::Shelf;

int main() {
  pluss::tils::OutputEngine out;
  // The second frame lists its features in the other order: they are matched by name, and the result keeps the order of the first.
  const DataFrame first({{"order", Shelf(pluss::make_series({1.0, 2.0}))}, {"total", Shelf(pluss::make_series({10.5, 20.0}))}});
  const DataFrame second({{"total", Shelf(pluss::make_series({7.25}))}, {"order", Shelf(pluss::make_series({3.0}))}});
  out.writeln(first.append(second).to_string());
  return 0;
}
