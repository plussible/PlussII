#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

#include <limits>

int main() {
  using namespace pluss::table;
  pluss::tils::OutputEngine out;
  const auto data = DataFrame({
      {"edge", Shelf(pluss::make_series({-20.0, 0.0, 20.0}))},
  });
  out.writeln(data.sigmoid());
  return 0;
}
