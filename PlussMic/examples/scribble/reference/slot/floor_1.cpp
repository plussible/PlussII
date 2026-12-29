#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

int main() {
  using pluss::scribble::Slot;
  pluss::tils::OutputEngine out;
  const auto data = Slot(pluss::make_series({-2.5, -0.5, 0.5, 2.9}));
  out.writeln(data.floor().tabelize());
  return 0;
}
