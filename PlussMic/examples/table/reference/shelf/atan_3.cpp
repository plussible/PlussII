#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

int main() {
  using namespace pluss::table;
  pluss::tils::OutputEngine out;
  auto edge = Shelf(pluss::make_series({-1000000000.0, 1000000000.0, 0.5}));
  out.writeln(edge.atan());
  return 0;
}
