#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

int main() {
  using pluss::kindle::Stream;
  pluss::tils::OutputEngine out;
  const auto data = Stream(pluss::make_series({-3.5, 0.0, 2.0, 100.0}));
  out.writeln(data.sign());
  return 0;
}
