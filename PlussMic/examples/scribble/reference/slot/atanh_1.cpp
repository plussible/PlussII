#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

int main() {
  using pluss::scribble::Slot;
  pluss::tils::OutputEngine out;
  const auto data = Slot(pluss::make_series({-0.5, 0.0, 0.5, 0.9}));
  out.writeln(data.atanh().tabelize());
  return 0;
}
