#include <pluss/pluss.h>
#include <pluss/tils.h>

using pluss::table::DataFrame;
using pluss::table::Shelf;

int main() {
  pluss::tils::OutputEngine out;
  // A feature that is numbers in one frame and text in the other is not converted.
  try {
    const DataFrame numbers({{"code", Shelf(pluss::make_series({1.0, 2.0}))}});
    const DataFrame labels({{"code", Shelf(pluss::make_note({"a", "b"}))}});
    numbers.append(labels);
  } catch (const pluss::Error& e) {
    out.writeln(e.message());
  }
  return 0;
}
