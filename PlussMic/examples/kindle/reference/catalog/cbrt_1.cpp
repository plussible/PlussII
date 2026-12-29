#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

#include <limits>

int main() {
  using pluss::kindle::Catalog;
  using pluss::kindle::Stream;
  pluss::tils::OutputEngine out;
  const auto data = Catalog({
      {"x", Stream(pluss::make_series({-27.0, -8.0, 0.0, 8.0, 27.0}))},
      {"name", Stream(pluss::make_note({"a", "b", "c", "d", "e"}))},
  });
  const auto result = data.cbrt();
  out.writeln(result.keys("x"));
  out.writeln(result.keys("name"));
  return 0;
}
