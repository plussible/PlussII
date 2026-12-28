#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

int main() {
  using namespace pluss::table;
  pluss::tils::OutputEngine out;
  auto edge = Shelf(pluss::make_series({1e-12, -50.0, 5.0}));
  out.writeln(edge.expm1());
  return 0;
}
