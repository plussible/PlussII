#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

#include <limits>

int main() {
  using pluss::kindle::Catalog;
  using pluss::kindle::Stream;
  pluss::tils::OutputEngine out;
  const auto data = Catalog({
      {"edge", Stream(pluss::make_series({1.5707963, 1.0, -1.5707963}))},
  });
  const auto result = data.tan();
  out.writeln(result.keys("edge"));
  return 0;
}
