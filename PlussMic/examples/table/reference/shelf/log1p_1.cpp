#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

int main() {
  using namespace pluss::table;
  pluss::tils::OutputEngine out;
  auto values = Shelf(pluss::make_series({0.0, 1.718281828459045, 9.0}));
  out.writeln(values.log1p());
  return 0;
}
