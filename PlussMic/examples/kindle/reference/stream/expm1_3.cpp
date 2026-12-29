#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

int main() {
  using pluss::kindle::Stream;
  pluss::tils::OutputEngine out;
  const auto edge = Stream(pluss::make_series({-50.0, 0.0, 800.0}));
  out.writeln(edge.expm1());
  return 0;
}
