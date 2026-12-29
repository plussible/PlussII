#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

int main() {
  using pluss::kindle::Stream;
  pluss::tils::OutputEngine out;
  const auto data = Stream(pluss::make_series({-0.5, 0.0, 0.5, 0.9}));
  out.writeln(data.atanh());
  return 0;
}
