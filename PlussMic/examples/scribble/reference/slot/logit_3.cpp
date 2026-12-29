#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

int main() {
  using pluss::scribble::Slot;
  pluss::tils::OutputEngine out;
  const auto edge = Slot(pluss::make_series({0.0, 0.5, 1.0, 1.5}));
  out.writeln(edge.logit().tabelize());
  return 0;
}
