#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

#include <limits>

int main() {
  using namespace pluss::table;
  pluss::tils::OutputEngine out;
  const auto data = DataFrame({
      {"x", Shelf(pluss::make_series({-27.0, -8.0, 0.0, 8.0, 27.0}))},
      {"name", Shelf(pluss::make_note({"a", "b", "c", "d", "e"}))},
  });
  out.writeln(data.cbrt());
  return 0;
}
