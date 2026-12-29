#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

int main() {
  using pluss::scribble::Slot;
  pluss::tils::OutputEngine out;
  const auto mixed = Slot::mix({1.0, "text", 2.0, 3.0});
  try {
    out.writeln(mixed.mad().to_dbl());
  } catch (const pluss::Error& e) {
    out.writeln(e.message());
  }
  return 0;
}
