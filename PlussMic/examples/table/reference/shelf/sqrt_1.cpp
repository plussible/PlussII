#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

int main() {
  using namespace pluss::table;
  pluss::tils::OutputEngine out;
  auto values = Shelf(pluss::make_series({0.0, 1.0, 4.0, 9.0}));
  out.writeln(values.sqrt());
  return 0;
}
