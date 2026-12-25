#include <pluss/pluss.h>
#include <pluss/tils.h>

using pluss::table::DataFrame;
using pluss::table::Shelf;

int main() {
  pluss::tils::OutputEngine out;
  // Whole numbers in one frame and decimal numbers in the other are different dtypes, and are not promoted.
  try {
    const DataFrame counts({{"units", Shelf(pluss::make_series({1, 2}))}});
    const DataFrame amounts({{"units", Shelf(pluss::make_series({1.5, 2.5}))}});
    counts.append(amounts);
  } catch (const pluss::Error& e) {
    out.writeln(e.message());
  }
  return 0;
}
