#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

int main() {
  using pluss::scribble::Slot;
  pluss::tils::OutputEngine out;
  const auto edge = Slot(pluss::make_series({-50.0, 0.0, 800.0}));
  out.writeln(edge.expm1().tabelize());
  return 0;
}
