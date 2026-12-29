#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

#include <limits>

int main() {
  using pluss::kindle::Stream;
  pluss::tils::OutputEngine out;
  const auto edge = Stream(pluss::make_series({std::numeric_limits<double>::quiet_NaN(), -1.0, 0.0}));
  out.writeln(edge.sign());
  return 0;
}
