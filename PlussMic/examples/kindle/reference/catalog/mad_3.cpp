#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

#include <limits>

int main() {
  using pluss::kindle::Catalog;
  using pluss::kindle::Stream;
  pluss::tils::OutputEngine out;
  const auto data = Catalog({
      {"a", Stream(pluss::make_series({1.0, 2.0, 3.0, 4.0, 100.0}))},
      {"b", Stream(pluss::make_series({10.0, 20.0, 30.0, 40.0, 50.0}), pluss::make_series(std::vector<bool>{true, true, true, true, false}))},
  });
  out.writeln("skipped:");
  out.writeln(data.mad());
  out.writeln("kept:");
  out.writeln(data.mad(pluss::kindle::Axis::Entry, false));
  return 0;
}
