#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

int main() {
  using pluss::kindle::Stream;
  pluss::tils::OutputEngine out;
  const auto counts = Stream(pluss::make_series(std::vector<std::int64_t>{-4, 0, 5, 6}), pluss::make_series(std::vector<bool>{true, true, false, true}));
  out.writeln(counts.sign());
  return 0;
}
