#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

int main() {
  using pluss::scribble::Slot;
  pluss::tils::OutputEngine out;
  const auto data = Slot(pluss::make_series({0.0, 1e-10, 1.0, -1.0}));
  out.writeln(data.expm1().tabelize());
  return 0;
}
