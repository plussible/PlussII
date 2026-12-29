#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

#include <limits>

int main() {
  using pluss::scribble::Registry;
  using pluss::scribble::Slot;
  pluss::tils::OutputEngine out;
  const auto data = Registry({{"m", Slot::mix({0.0, "text", 1.5707963267948966})}});
  try {
    out.writeln(data.sin());
  } catch (const pluss::Error& e) {
    out.writeln(e.message());
  }
  return 0;
}
