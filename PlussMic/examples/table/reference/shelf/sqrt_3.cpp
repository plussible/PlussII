#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

int main() {
  using namespace pluss::table;
  pluss::tils::OutputEngine out;
  auto edge = Shelf(pluss::make_series({-1.0, 0.0, 2.25}));
  out.writeln(edge.sqrt());
  return 0;
}
