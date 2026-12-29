#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

int main() {
  using pluss::scribble::Slot;
  pluss::tils::OutputEngine out;
  const auto edge = Slot(pluss::make_series({1.5707963, 1.0, -1.5707963}));
  out.writeln(edge.tan().tabelize());
  return 0;
}
