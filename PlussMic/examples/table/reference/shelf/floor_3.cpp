#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

int main() {
  using namespace pluss::table;
  pluss::tils::OutputEngine out;
  auto edge = Shelf(pluss::make_series({0.9999999, -0.0000001, 1e15}));
  out.writeln(edge.floor());
  return 0;
}
