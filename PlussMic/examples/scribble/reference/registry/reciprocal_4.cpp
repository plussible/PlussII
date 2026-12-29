#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

#include <limits>

int main() {
  using pluss::scribble::Registry;
  using pluss::scribble::Slot;
  pluss::tils::OutputEngine out;
  const auto data = Registry({{"m", Slot::mix({0.5, "text", 2.0})}});
  try {
    out.writeln(data.reciprocal());
  } catch (const pluss::Error& e) {
    out.writeln(e.message());
  }
  return 0;
}
