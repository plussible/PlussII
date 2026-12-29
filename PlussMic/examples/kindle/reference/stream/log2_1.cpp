#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

int main() {
  using pluss::kindle::Stream;
  pluss::tils::OutputEngine out;
  const auto data = Stream(pluss::make_series({1.0, 2.0, 8.0, 0.5}));
  out.writeln(data.log2());
  return 0;
}
