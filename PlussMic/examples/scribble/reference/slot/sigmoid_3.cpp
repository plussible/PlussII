#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

int main() {
  using pluss::scribble::Slot;
  pluss::tils::OutputEngine out;
  const auto edge = Slot(pluss::make_series({-20.0, 0.0, 20.0}));
  out.writeln(edge.sigmoid().tabelize());
  return 0;
}
