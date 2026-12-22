#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto frame = DataFrame({
      {"a", Shelf(pluss::make_series({1.0, 4.0, 9.0}))},
      {"b", Shelf(pluss::make_series({2.0, 3.0, 5.0}))},
  });
  DataFrame bad;
  try {
    auto out = bad.flow([](const DataFrame& f) {
      return f.drop({"b"}).add(1.0);
    });
  } catch (const pluss::Error& e) {
    std::cout << "flow: " << e.message() << "\n";
  }
  return 0;
}
