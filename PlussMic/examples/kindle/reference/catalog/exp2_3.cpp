#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

#include <limits>

int main() {
  using pluss::kindle::Catalog;
  using pluss::kindle::Stream;
  pluss::tils::OutputEngine out;
  const auto data = Catalog({
      {"edge", Stream(pluss::make_series({-1075.0, -1.0, 1024.0}))},
  });
  const auto result = data.exp2();
  out.writeln(result.keys("edge"));
  return 0;
}
