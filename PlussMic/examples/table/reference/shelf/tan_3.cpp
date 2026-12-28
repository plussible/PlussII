#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

int main() {
  using namespace pluss::table;
  pluss::tils::OutputEngine out;
  auto edge = Shelf(pluss::make_series({1.5707963268, 1.5707963267948966, 3.1415926536}));
  out.writeln(edge.tan());
  return 0;
}
