#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

int main() {
  using pluss::kindle::Stream;
  pluss::tils::OutputEngine out;
  const auto edge = Stream(pluss::make_series({-3.0, 0.0, 3.0, 10.0}));
  out.writeln(edge.erfc());
  return 0;
}
