#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto times = Stream(pluss::make_timeline({"2025-01-01", "2025-02-01", "2025-03-01"}));
  std::cout << times.replace(pluss::make_timeline({"2025-02-01"}), pluss::make_timeline({"1999-01-01"})).to_string() << "\n";
  std::cout << times.replace(pluss::make_timeline({"2025-02-01"}), pluss::series::null).to_string() << "\n";
  return 0;
}
