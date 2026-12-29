#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

int main() {
  using pluss::kindle::Stream;
  pluss::tils::OutputEngine out;
  const auto edge = Stream(pluss::make_series({-10.0, 0.0, 2.0}));
  out.writeln(edge.cbrt());
  return 0;
}
