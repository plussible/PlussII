#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

int main() {
  using pluss::kindle::Stream;
  pluss::tils::OutputEngine out;
  const auto edge = Stream(pluss::make_series({1.5707963, 1.0, -1.5707963}));
  out.writeln(edge.tan());
  return 0;
}
