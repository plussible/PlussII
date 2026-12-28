#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

int main() {
  using namespace pluss::table;
  pluss::tils::OutputEngine out;
  auto edge = Shelf(pluss::make_series({0.0, -1.0, 1e-300}));
  out.writeln(edge.log10());
  return 0;
}
