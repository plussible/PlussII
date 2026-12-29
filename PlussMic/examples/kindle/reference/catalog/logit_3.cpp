#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

#include <limits>

int main() {
  using pluss::kindle::Catalog;
  using pluss::kindle::Stream;
  pluss::tils::OutputEngine out;
  const auto data = Catalog({
      {"edge", Stream(pluss::make_series({0.0, 0.5, 1.0, 1.5}))},
  });
  const auto result = data.logit();
  out.writeln(result.keys("edge"));
  return 0;
}
