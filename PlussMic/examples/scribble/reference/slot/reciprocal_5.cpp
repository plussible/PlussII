#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

int main() {
  using pluss::scribble::Slot;
  pluss::tils::OutputEngine out;
  const auto mixed = Slot::mix({0.5, "text", 2.0});
  const auto result = mixed.reciprocal(pluss::scribble::Policy::series_only);
  out.writeln(result.slice(0, 1).value().to_dbl());
  out.writeln(result.slice(1, 2).value().to_str());
  out.writeln(result.slice(2, 3).value().to_dbl());
  return 0;
}
