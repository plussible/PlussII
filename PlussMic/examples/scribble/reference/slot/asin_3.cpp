#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

int main() {
  using pluss::scribble::Slot;
  pluss::tils::OutputEngine out;
  const auto edge = Slot(pluss::make_series({-2.0, 0.5, 2.0}));
  out.writeln(edge.asin().tabelize());
  return 0;
}
