#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

#include <limits>

int main() {
  using pluss::scribble::Registry;
  using pluss::scribble::Slot;
  pluss::tils::OutputEngine out;
  const auto data = Registry({
      {"edge", Slot(pluss::make_series({0.0, 0.5, -4.0}))},
  });
  const auto result = data.reciprocal();
  out.writeln(result.tracks("edge").tabelize());
  return 0;
}
