#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

int main() {
  using pluss::scribble::Slot;
  pluss::tils::OutputEngine out;
  const auto data = Slot(pluss::make_series({-2.5, -0.5, 0.5, 2.1}));
  out.writeln(data.ceil().tabelize());
  return 0;
}
