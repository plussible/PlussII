#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

int main() {
  using pluss::scribble::Slot;
  pluss::tils::OutputEngine out;
  const auto edge = Slot(pluss::make_series({-4.0, 0.0, 16.0}));
  out.writeln(edge.sqrt().tabelize());
  return 0;
}
