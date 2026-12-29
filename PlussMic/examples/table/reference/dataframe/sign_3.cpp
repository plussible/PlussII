#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

#include <limits>

int main() {
  using namespace pluss::table;
  pluss::tils::OutputEngine out;
  const auto data = DataFrame({
      {"edge", Shelf(pluss::make_series({std::numeric_limits<double>::quiet_NaN(), -1.0, 0.0}))},
  });
  out.writeln(data.sign());
  return 0;
}
