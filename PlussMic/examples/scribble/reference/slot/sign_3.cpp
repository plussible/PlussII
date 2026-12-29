#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

#include <limits>

int main() {
  using pluss::scribble::Slot;
  pluss::tils::OutputEngine out;
  const auto edge = Slot(pluss::make_series({std::numeric_limits<double>::quiet_NaN(), -1.0, 0.0}));
  out.writeln(edge.sign().tabelize());
  return 0;
}
