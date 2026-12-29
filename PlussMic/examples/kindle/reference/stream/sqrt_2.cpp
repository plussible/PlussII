#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

int main() {
  using pluss::kindle::Stream;
  pluss::tils::OutputEngine out;
  const auto counts = Stream(pluss::make_series(std::vector<std::int64_t>{4, 9, 16, 17}), pluss::make_series(std::vector<bool>{true, true, false, true}));
  out.writeln(counts.sqrt());
  return 0;
}
