#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

int main() {
  using pluss::scribble::Slot;
  pluss::tils::OutputEngine out;
  const auto edge = Slot(pluss::make_series({-1.0, -1.1, 3.0}));
  out.writeln(edge.floor().tabelize());
  return 0;
}
