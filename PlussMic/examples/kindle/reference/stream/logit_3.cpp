#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

int main() {
  using pluss::kindle::Stream;
  pluss::tils::OutputEngine out;
  const auto edge = Stream(pluss::make_series({0.0, 0.5, 1.0, 1.5}));
  out.writeln(edge.logit());
  return 0;
}
