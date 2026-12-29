#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

int main() {
  using pluss::kindle::Stream;
  pluss::tils::OutputEngine out;
  const auto counts = Stream(pluss::make_series(std::vector<std::int64_t>{1, 2, 50, 3, 4}), pluss::make_series(std::vector<bool>{true, true, false, true, true}));
  out.writeln(counts.mad().to_dbl());
  return 0;
}
