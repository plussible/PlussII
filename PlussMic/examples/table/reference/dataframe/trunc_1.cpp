#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

#include <limits>

int main() {
  using namespace pluss::table;
  pluss::tils::OutputEngine out;
  const auto data = DataFrame({
      {"x", Shelf(pluss::make_series({-2.7, -0.5, 0.5, 2.7}))},
      {"name", Shelf(pluss::make_note({"a", "b", "c", "d"}))},
  });
  out.writeln(data.trunc());
  return 0;
}
