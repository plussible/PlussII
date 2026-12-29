#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

#include <limits>

int main() {
  using pluss::scribble::Registry;
  using pluss::scribble::Slot;
  pluss::tils::OutputEngine out;
  const auto data = Registry({{"m", Slot::mix({1.0, "text", 2.0, 3.0, 4.0, 100.0})}});
  out.writeln(data.mad(pluss::scribble::Axis::State, true, pluss::scribble::Policy::series_only).tabelize());
  return 0;
}
