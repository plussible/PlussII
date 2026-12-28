#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

int main() {
  using namespace pluss::table;
  pluss::tils::OutputEngine out;
  auto counts = Shelf(pluss::make_series(std::vector<std::int64_t>{1, 10, 100, 1000}), pluss::make_series(std::vector<bool>{true, false, true, true}));
  out.writeln(counts.log10());
  return 0;
}
