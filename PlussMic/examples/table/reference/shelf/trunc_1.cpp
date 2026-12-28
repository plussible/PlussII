#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

int main() {
  using namespace pluss::table;
  pluss::tils::OutputEngine out;
  auto values = Shelf(pluss::make_series({2.7, -2.7, 3.0, -0.5}));
  out.writeln(values.trunc());
  return 0;
}
