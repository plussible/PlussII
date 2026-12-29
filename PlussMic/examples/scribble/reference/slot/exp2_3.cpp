#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

int main() {
  using pluss::scribble::Slot;
  pluss::tils::OutputEngine out;
  const auto edge = Slot(pluss::make_series({-1075.0, -1.0, 1024.0}));
  out.writeln(edge.exp2().tabelize());
  return 0;
}
