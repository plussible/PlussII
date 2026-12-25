#include <pluss/pluss.h>
#include <pluss/tils.h>

using pluss::table::DataFrame;
using pluss::table::Shelf;

int main() {
  pluss::tils::OutputEngine out;
  // Frames with no labels of their own: the result is numbered from 0 across both.
  const DataFrame first({{"amount", Shelf(pluss::make_series({100.0, 150.0}))}});
  const DataFrame second({{"amount", Shelf(pluss::make_series({200.0}))}});
  out.writeln(first.append(second).to_string());
  return 0;
}
