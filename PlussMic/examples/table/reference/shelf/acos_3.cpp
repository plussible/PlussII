#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

int main() {
  using namespace pluss::table;
  pluss::tils::OutputEngine out;
  auto edge = Shelf(pluss::make_series({2.0, -2.0, 1.0000001}));
  out.writeln(edge.acos());
  return 0;
}
