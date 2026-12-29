#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

int main() {
  using pluss::kindle::Stream;
  pluss::tils::OutputEngine out;
  const auto edge = Stream(pluss::make_series({0.0, -1.0, 0.5, 100.0}));
  out.writeln(edge.lgamma());
  return 0;
}
