#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

#include <limits>

int main() {
  using pluss::kindle::Catalog;
  using pluss::kindle::Stream;
  pluss::tils::OutputEngine out;
  const auto data = Catalog({
      {"n", Stream(pluss::make_series(std::vector<std::int64_t>{4, 9, 16, 17}), pluss::make_series(std::vector<bool>{true, true, false, true}))},
  });
  const auto result = data.sqrt();
  out.writeln(result.keys("n"));
  return 0;
}
