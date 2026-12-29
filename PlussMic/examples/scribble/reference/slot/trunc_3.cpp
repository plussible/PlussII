#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

int main() {
  using pluss::scribble::Slot;
  pluss::tils::OutputEngine out;
  const auto edge = Slot(pluss::make_series({-1.9, 1.9, 4.0}));
  out.writeln(edge.trunc().tabelize());
  return 0;
}
