#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

int main() {
  using namespace pluss::table;
  pluss::tils::OutputEngine out;
  auto values = Shelf(pluss::make_series({-1.0, 0.0, 0.5, 1.0}));
  out.writeln(values.asin());
  return 0;
}
