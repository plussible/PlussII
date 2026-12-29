#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

int main() {
  using pluss::scribble::Slot;
  pluss::tils::OutputEngine out;
  const auto data = Slot(pluss::make_series({0.5, 1.0, 2.0, 5.0}));
  out.writeln(data.lgamma().tabelize());
  return 0;
}
