#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

int main() {
  using namespace pluss::table;
  pluss::tils::OutputEngine out;
  auto values = Shelf(pluss::make_series({-1.0, 0.0, 1.0, 1000000000.0}));
  out.writeln(values.atan());
  return 0;
}
