#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

int main() {
  using pluss::kindle::Stream;
  pluss::tils::OutputEngine out;
  const auto data = Stream(pluss::make_series({-1.0, 0.0, 0.5, 10.0}));
  out.writeln(data.exp2());
  return 0;
}
