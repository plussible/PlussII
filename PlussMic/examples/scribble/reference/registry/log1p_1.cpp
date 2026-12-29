#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

#include <limits>

int main() {
  using pluss::scribble::Registry;
  using pluss::scribble::Slot;
  pluss::tils::OutputEngine out;
  const auto data = Registry({
      {"x", Slot(pluss::make_series({0.0, 1e-10, 1.0, 9.0}))},
      {"name", Slot(pluss::make_note({"a", "b", "c", "d"}))},
  });
  const auto result = data.log1p();
  out.writeln(result.tracks("x").tabelize());
  out.writeln(result.tracks("name").tabelize());
  return 0;
}
