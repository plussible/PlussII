#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

#include <limits>

int main() {
  using pluss::kindle::Catalog;
  using pluss::kindle::Stream;
  pluss::tils::OutputEngine out;
  const auto data = Catalog({
      {"x", Stream(pluss::make_series({0.0, 1.5707963267948966, 3.141592653589793}))},
      {"name", Stream(pluss::make_note({"a", "b", "c"}))},
  });
  const auto result = data.cos();
  out.writeln(result.keys("x"));
  out.writeln(result.keys("name"));
  return 0;
}
