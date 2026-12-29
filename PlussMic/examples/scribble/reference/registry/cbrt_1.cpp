#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

#include <limits>

int main() {
  using pluss::scribble::Registry;
  using pluss::scribble::Slot;
  pluss::tils::OutputEngine out;
  const auto data = Registry({
      {"x", Slot(pluss::make_series({-27.0, -8.0, 0.0, 8.0, 27.0}))},
      {"name", Slot(pluss::make_note({"a", "b", "c", "d", "e"}))},
  });
  const auto result = data.cbrt();
  out.writeln(result.tracks("x").tabelize());
  out.writeln(result.tracks("name").tabelize());
  return 0;
}
