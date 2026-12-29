#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

int main() {
  using pluss::scribble::Slot;
  pluss::tils::OutputEngine out;
  const auto data = Slot(pluss::make_series({-2.5, 2.25, 3.0, 0.75}));
  out.writeln(data.frac().tabelize());
  return 0;
}
