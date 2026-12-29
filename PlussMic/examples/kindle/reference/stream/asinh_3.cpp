#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

int main() {
  using pluss::kindle::Stream;
  pluss::tils::OutputEngine out;
  const auto edge = Stream(pluss::make_series({-5.0, 0.0, 5.0}));
  out.writeln(edge.asinh());
  return 0;
}
