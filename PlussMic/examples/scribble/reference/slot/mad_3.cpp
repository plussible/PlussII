#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

int main() {
  using pluss::scribble::Slot;
  pluss::tils::OutputEngine out;
  const auto same = Slot(pluss::make_series({7.0, 7.0, 7.0}));
  out.writeln(same.mad().to_dbl());
  return 0;
}
