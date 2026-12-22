#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto entries = Shelf(pluss::make_note({"key=value", "no-equals", "a=b=c", "x"}),
      pluss::make_series(std::vector<bool>{true, true, true, false}));
  Shelf bad;
  try {
    auto out2 = bad.partition("=", "kv");
  } catch (const pluss::Error& e) {
    std::cout << "partition: " << e.message() << "\n";
  }
  return 0;
}
