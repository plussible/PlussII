#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

#include <limits>

int main() {
  using pluss::scribble::Registry;
  using pluss::scribble::Slot;
  pluss::tils::OutputEngine out;
  const auto data = Registry({
      {"edge", Slot(pluss::make_series({1.5707963, 1.0, -1.5707963}))},
  });
  const auto result = data.tan();
  out.writeln(result.tracks("edge").tabelize());
  return 0;
}
