#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

int main() {
  using pluss::kindle::Stream;
  pluss::tils::OutputEngine out;
  const auto edge = Stream(pluss::make_series({-1000000000.0, 0.0, 1000000000.0}));
  out.writeln(edge.atan());
  return 0;
}
