#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

int main() {
  using pluss::scribble::Slot;
  pluss::tils::OutputEngine out;
  const auto data = Slot(pluss::make_series({0.0, 1.0, 4.0, 2.25}));
  out.writeln(data.sqrt().tabelize());
  return 0;
}
