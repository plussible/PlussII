#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

int main() {
  using pluss::kindle::Stream;
  pluss::tils::OutputEngine out;
  const auto data = Stream(pluss::make_series({-2.7, -0.5, 0.5, 2.7}));
  out.writeln(data.trunc());
  return 0;
}
