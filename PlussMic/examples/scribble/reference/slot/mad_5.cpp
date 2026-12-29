#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

int main() {
  using pluss::scribble::Slot;
  pluss::tils::OutputEngine out;
  const auto mixed = Slot::mix({1.0, "text", 2.0, 3.0, 4.0, 100.0});
  out.writeln(mixed.mad(pluss::scribble::Policy::series_only).to_dbl());
  return 0;
}
