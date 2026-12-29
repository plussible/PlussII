#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

int main() {
  using pluss::scribble::Slot;
  pluss::tils::OutputEngine out;
  const auto edge = Slot(pluss::make_series({-1000.0, 0.0, 1000.0}));
  out.writeln(edge.cosh().tabelize());
  return 0;
}
