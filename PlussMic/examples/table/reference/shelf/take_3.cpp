#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto scores = Shelf(pluss::make_series({10.0, 20.0, 30.0}));
  try {
    std::vector<std::int64_t> bad_picks{10};
    auto bad = scores.take(bad_picks);
  } catch (const pluss::Error& e) {
    std::cout << e.message();
  }
  return 0;
}
