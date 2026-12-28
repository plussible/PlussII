#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

int main() {
  using namespace pluss::table;
  pluss::tils::OutputEngine out;
  auto counts = Shelf(pluss::make_series(std::vector<std::int64_t>{-5, 0, 7, 3}), pluss::make_series(std::vector<bool>{true, false, true, true}));
  out.writeln(counts.sign());
  return 0;
}
