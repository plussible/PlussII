#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

int main() {
  using pluss::kindle::Stream;
  pluss::tils::OutputEngine out;
  const auto data = Stream(pluss::make_series({1.0, 2.0, 3.0, 4.0, 100.0}));
  out.writeln(data.mad().to_dbl());
  return 0;
}
