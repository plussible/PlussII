#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

#include <limits>

int main() {
  using pluss::scribble::Registry;
  using pluss::scribble::Slot;
  pluss::tils::OutputEngine out;
  const auto data = Registry({
      {"edge", Slot(pluss::make_series({0.0, 0.5, 1.0, 1.5}))},
  });
  const auto result = data.logit();
  out.writeln(result.tracks("edge").tabelize());
  return 0;
}
