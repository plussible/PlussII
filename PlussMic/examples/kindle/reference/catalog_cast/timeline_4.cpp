#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"n", Stream(pluss::make_note({"1", "2", "x"}))},
      {"v", Stream(pluss::make_series({1.0, 2.0, 3.0}))},
      {"when", Stream(pluss::make_note({"2024-01-01", "2024-02-01", "2024-03-01"}))},
  });
  try {
    std::cout << data.keys({"n"}).cast().timeline() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "timeline: " << e.message() << "\n";
  }
  return 0;
}
