#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

int main() {
  using namespace pluss::table;
  pluss::tils::OutputEngine out;
  auto edge = Shelf(pluss::make_series({10.0, -10.0, 1e-9}));
  out.writeln(edge.cosh());
  return 0;
}
