#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

int main() {
  using pluss::kindle::Stream;
  pluss::tils::OutputEngine out;
  const auto edge = Stream(pluss::make_series({-4.0, 0.0, 16.0}));
  out.writeln(edge.sqrt());
  return 0;
}
