#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

int main() {
  using pluss::kindle::Stream;
  pluss::tils::OutputEngine out;
  const auto data = Stream(pluss::make_series({1.0, 10.0, 100.0, 0.001}));
  out.writeln(data.log10());
  return 0;
}
