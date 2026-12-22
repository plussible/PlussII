#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto words = Shelf(pluss::make_note({"a", "b"}));
  try {
    auto bad = words.scan(ScanStatistic::Sum);
  } catch (const pluss::Error& e) {
    std::cout << e.message();
  }
  return 0;
}
