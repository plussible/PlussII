#include <pluss/pluss.h>
#include <pluss/tils.h>

using pluss::table::DataFrame;
using pluss::table::Shelf;

int main() {
  pluss::tils::OutputEngine out;
  // Each frame labels its cases. The labelled frames are stacked with append and with extend.
  const DataFrame january({{"amount", Shelf(pluss::make_series({100.0, 150.0}))}}, Shelf(pluss::make_note({"a", "b"})));
  const DataFrame february({{"amount", Shelf(pluss::make_series({200.0, 50.0}))}}, Shelf(pluss::make_note({"c", "d"})));
  out.writeln("append");
  out.writeln(january.append(february).to_string());
  out.writeln("extend");
  out.writeln(january.extend(february).to_string());
  return 0;
}
