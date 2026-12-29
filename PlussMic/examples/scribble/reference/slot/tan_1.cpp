#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

int main() {
  using pluss::scribble::Slot;
  pluss::tils::OutputEngine out;
  const auto data = Slot(pluss::make_series({0.0, 0.7853981633974483, -0.7853981633974483}));
  out.writeln(data.tan().tabelize());
  return 0;
}
