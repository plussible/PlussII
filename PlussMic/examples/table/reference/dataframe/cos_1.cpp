#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

#include <limits>

int main() {
  using namespace pluss::table;
  pluss::tils::OutputEngine out;
  const auto data = DataFrame({
      {"x", Shelf(pluss::make_series({0.0, 1.5707963267948966, 3.141592653589793}))},
      {"name", Shelf(pluss::make_note({"a", "b", "c"}))},
  });
  out.writeln(data.cos());
  return 0;
}
