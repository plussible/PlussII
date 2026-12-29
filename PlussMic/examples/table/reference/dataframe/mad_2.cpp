#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

#include <limits>

int main() {
  using namespace pluss::table;
  pluss::tils::OutputEngine out;
  const auto data = DataFrame({
      {"a", Shelf(pluss::make_series({1.0, 2.0, 3.0, 4.0, 100.0}))},
      {"b", Shelf(pluss::make_series({10.0, 20.0, 30.0, 40.0, 50.0}))},
  });
  out.writeln(data.mad(Axis::Feature));
  return 0;
}
