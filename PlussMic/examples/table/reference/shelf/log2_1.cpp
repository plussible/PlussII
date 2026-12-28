#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

int main() {
  using namespace pluss::table;
  pluss::tils::OutputEngine out;
  auto values = Shelf(pluss::make_series({1.0, 2.0, 1024.0, 0.5}));
  out.writeln(values.log2());
  return 0;
}
