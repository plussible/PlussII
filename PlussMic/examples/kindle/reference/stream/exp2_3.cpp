#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

int main() {
  using pluss::kindle::Stream;
  pluss::tils::OutputEngine out;
  const auto edge = Stream(pluss::make_series({-1075.0, -1.0, 1024.0}));
  out.writeln(edge.exp2());
  return 0;
}
