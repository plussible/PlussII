#include <pluss/pluss.h>
#include <pluss/tils.h>

using pluss::table::DataFrame;
using pluss::table::Shelf;

int main() {
  pluss::tils::OutputEngine out;
  // January and February orders, with the same two features.
  const DataFrame january({{"order", Shelf(pluss::make_series({1.0, 2.0}))}, {"city", Shelf(pluss::make_note({"Accra", "Tema"}))}});
  const DataFrame february({{"order", Shelf(pluss::make_series({3.0, 4.0, 5.0}))}, {"city", Shelf(pluss::make_note({"Kumasi", "Accra", "Tema"}))}});
  out.writeln(january.append(february).to_string());
  return 0;
}
