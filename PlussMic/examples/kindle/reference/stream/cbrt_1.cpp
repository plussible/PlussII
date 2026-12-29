#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

int main() {
  using pluss::kindle::Stream;
  pluss::tils::OutputEngine out;
  const auto data = Stream(pluss::make_series({-27.0, -8.0, 0.0, 8.0, 27.0}));
  out.writeln(data.cbrt());
  return 0;
}
