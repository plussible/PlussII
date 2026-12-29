#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

int main() {
  using pluss::scribble::Slot;
  pluss::tils::OutputEngine out;
  const auto data = Slot(pluss::make_series({0.0, 1.5707963267948966, 3.141592653589793}));
  out.writeln(data.sin().tabelize());
  return 0;
}
