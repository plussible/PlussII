#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

int main() {
  using pluss::scribble::Slot;
  pluss::tils::OutputEngine out;
  const auto edge = Slot(pluss::make_series({-3.0, 0.0, 3.0, 10.0}));
  out.writeln(edge.erfc().tabelize());
  return 0;
}
