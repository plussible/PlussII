#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

int main() {
  using pluss::scribble::Slot;
  pluss::tils::OutputEngine out;
  const auto mixed = Slot::mix({-3.5, "text", 0.0});
  try {
    out.writeln(mixed.sign().tabelize());
  } catch (const pluss::Error& e) {
    out.writeln(e.message());
  }
  return 0;
}
