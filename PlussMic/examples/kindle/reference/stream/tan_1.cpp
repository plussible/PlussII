#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

int main() {
  using pluss::kindle::Stream;
  pluss::tils::OutputEngine out;
  const auto data = Stream(pluss::make_series({0.0, 0.7853981633974483, -0.7853981633974483}));
  out.writeln(data.tan());
  return 0;
}
