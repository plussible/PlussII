#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto times = Stream(pluss::make_timeline({"2025-01-01", "2025-02-01", "2025-03-01"}), pluss::make_series({true, false, true}));
  std::cout << times.fillnull(pluss::make_timeline({"2000-01-01"})).to_string() << "\n";
  return 0;
}
