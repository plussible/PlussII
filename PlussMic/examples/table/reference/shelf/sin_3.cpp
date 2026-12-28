#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

int main() {
  using namespace pluss::table;
  pluss::tils::OutputEngine out;
  auto edge = Shelf(pluss::make_series({3.1415926536, -1.5707963268, 100.0}));
  out.writeln(edge.sin());
  return 0;
}
