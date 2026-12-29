#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

#include <limits>

int main() {
  using pluss::scribble::Registry;
  using pluss::scribble::Slot;
  pluss::tils::OutputEngine out;
  const auto data = Registry({{"m", Slot::mix({1.0, "text", 10.0})}});
  try {
    out.writeln(data.log10());
  } catch (const pluss::Error& e) {
    out.writeln(e.message());
  }
  return 0;
}
