#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

#include <limits>

int main() {
  using pluss::scribble::Registry;
  using pluss::scribble::Slot;
  pluss::tils::OutputEngine out;
  const auto data = Registry({
      {"a", Slot(pluss::make_series({1.0, 2.0, 3.0, 4.0, 100.0}))},
      {"b", Slot(pluss::make_series({10.0, 20.0, 30.0, 40.0, 50.0}))},
  });
  out.writeln(data.mad(pluss::scribble::Axis::Field).tabelize());
  return 0;
}
