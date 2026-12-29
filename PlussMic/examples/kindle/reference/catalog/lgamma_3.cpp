#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

#include <limits>

int main() {
  using pluss::kindle::Catalog;
  using pluss::kindle::Stream;
  pluss::tils::OutputEngine out;
  const auto data = Catalog({
      {"edge", Stream(pluss::make_series({0.0, -1.0, 0.5, 100.0}))},
  });
  const auto result = data.lgamma();
  out.writeln(result.keys("edge"));
  return 0;
}
