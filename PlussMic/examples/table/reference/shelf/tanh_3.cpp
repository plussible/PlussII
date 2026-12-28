#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

int main() {
  using namespace pluss::table;
  pluss::tils::OutputEngine out;
  auto edge = Shelf(pluss::make_series({20.0, -20.0, 0.5}));
  out.writeln(edge.tanh());
  return 0;
}
