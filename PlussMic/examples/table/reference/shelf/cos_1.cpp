#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

int main() {
  using namespace pluss::table;
  pluss::tils::OutputEngine out;
  auto values = Shelf(pluss::make_series({0.0, 0.5235987756, 1.5707963268}));
  out.writeln(values.cos());
  return 0;
}
