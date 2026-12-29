#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

int main() {
  using pluss::scribble::Slot;
  pluss::tils::OutputEngine out;
  const auto data = Slot(pluss::make_series({-27.0, -8.0, 0.0, 8.0, 27.0}));
  out.writeln(data.cbrt().tabelize());
  return 0;
}
