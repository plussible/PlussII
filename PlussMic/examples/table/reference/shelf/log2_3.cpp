#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

int main() {
  using namespace pluss::table;
  pluss::tils::OutputEngine out;
  auto edge = Shelf(pluss::make_series({0.0, -1.0, 3.0}));
  out.writeln(edge.log2());
  return 0;
}
