#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

int main() {
  using namespace pluss::table;
  pluss::tils::OutputEngine out;
  auto values = Shelf(pluss::make_series({-3.5, 0.0, 2.0, 1e-300}));
  out.writeln(values.sign());
  return 0;
}
