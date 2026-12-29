#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

int main() {
  using pluss::scribble::Slot;
  pluss::tils::OutputEngine out;
  const auto edge = Slot(pluss::make_series({-1.0, 0.0, 1.0, 2.0}));
  out.writeln(edge.atanh().tabelize());
  return 0;
}
