#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

int main() {
  using namespace pluss::table;
  pluss::tils::OutputEngine out;
  auto values = Shelf(pluss::make_series({1.0, 10.0, 1000.0, 0.01}));
  out.writeln(values.log10());
  return 0;
}
