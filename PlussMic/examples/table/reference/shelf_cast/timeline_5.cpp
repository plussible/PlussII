#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto lengths = Shelf(pluss::duration::nanos(std::vector<std::int64_t>{5}, {1}));

  try {
    auto out = lengths.cast().timeline();
  } catch (const pluss::Error& e) {
    std::cout << e.message() << "\n";
  }
  return 0;
}
