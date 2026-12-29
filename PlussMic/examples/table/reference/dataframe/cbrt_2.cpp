#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

#include <limits>

int main() {
  using namespace pluss::table;
  pluss::tils::OutputEngine out;
  const auto data = DataFrame({
      {"n", Shelf(pluss::make_series(std::vector<std::int64_t>{1, 8, 64, 65}), pluss::make_series(std::vector<bool>{true, true, false, true}))},
  });
  out.writeln(data.cbrt());
  return 0;
}
