#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

int main() {
  using pluss::scribble::Slot;
  pluss::tils::OutputEngine out;
  const auto data = Slot(pluss::make_series({0.5, 2.0, -4.0, 10.0}));
  out.writeln(data.reciprocal().tabelize());
  return 0;
}
