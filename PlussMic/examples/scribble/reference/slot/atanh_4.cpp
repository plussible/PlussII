#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

int main() {
  using pluss::scribble::Slot;
  pluss::tils::OutputEngine out;
  const auto mixed = Slot::mix({-0.5, "text", 0.0});
  try {
    out.writeln(mixed.atanh().tabelize());
  } catch (const pluss::Error& e) {
    out.writeln(e.message());
  }
  return 0;
}
