#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

int main() {
  using pluss::scribble::Slot;
  pluss::tils::OutputEngine out;
  const auto data = Slot(pluss::make_series({-3.5, 0.0, 2.0, 100.0}));
  out.writeln(data.sign().tabelize());
  return 0;
}
