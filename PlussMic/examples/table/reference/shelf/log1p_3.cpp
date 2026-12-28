#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

int main() {
  using namespace pluss::table;
  pluss::tils::OutputEngine out;
  auto edge = Shelf(pluss::make_series({1e-12, -1.0, -2.0}));
  out.writeln(edge.log1p());
  return 0;
}
