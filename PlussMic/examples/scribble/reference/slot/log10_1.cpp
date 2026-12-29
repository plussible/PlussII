#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

int main() {
  using pluss::scribble::Slot;
  pluss::tils::OutputEngine out;
  const auto data = Slot(pluss::make_series({1.0, 10.0, 100.0, 0.001}));
  out.writeln(data.log10().tabelize());
  return 0;
}
