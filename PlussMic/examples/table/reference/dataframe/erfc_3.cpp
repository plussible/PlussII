#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

#include <limits>

int main() {
  using namespace pluss::table;
  pluss::tils::OutputEngine out;
  const auto data = DataFrame({
      {"edge", Shelf(pluss::make_series({-3.0, 0.0, 3.0, 10.0}))},
  });
  out.writeln(data.erfc());
  return 0;
}
