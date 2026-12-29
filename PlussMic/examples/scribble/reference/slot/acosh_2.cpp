#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

int main() {
  using pluss::scribble::Slot;
  pluss::tils::OutputEngine out;
  const auto counts = Slot(pluss::make_series(std::vector<std::int64_t>{1, 5, 9, 10}), pluss::make_series(std::vector<bool>{true, true, false, true}));
  out.writeln(counts.acosh().tabelize());
  return 0;
}
