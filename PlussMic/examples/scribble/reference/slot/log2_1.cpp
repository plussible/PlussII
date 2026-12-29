#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

int main() {
  using pluss::scribble::Slot;
  pluss::tils::OutputEngine out;
  const auto data = Slot(pluss::make_series({1.0, 2.0, 8.0, 0.5}));
  out.writeln(data.log2().tabelize());
  return 0;
}
