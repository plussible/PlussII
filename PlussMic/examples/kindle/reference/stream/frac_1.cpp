#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

int main() {
  using pluss::kindle::Stream;
  pluss::tils::OutputEngine out;
  const auto data = Stream(pluss::make_series({-2.5, 2.25, 3.0, 0.75}));
  out.writeln(data.frac());
  return 0;
}
