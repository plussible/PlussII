#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto df = DataFrame({
      {"city", Shelf(pluss::make_note({"A", "A", "B", "B", "B"}))},
      {"channel", Shelf(pluss::make_note({"Cash", "Card", "Cash", "Cash", "Card"}))},
  });
  DataFrame bad;
  try {
    auto array = bad.contingency("city", "channel")
                   .to_array()
                   .to(pluss::codem::Platform::CPU)
                   .contiguous();
  } catch (const pluss::Error& e) {
    std::cout << "to_array: " << e.message() << "\n";
  }
  return 0;
}
