#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

#include <limits>

int main() {
  using namespace pluss::table;
  pluss::tils::OutputEngine out;
  const auto data = DataFrame({
      {"edge", Shelf(pluss::make_series({0.5, 1.0, 10.0}))},
  });
  out.writeln(data.acosh());
  return 0;
}
