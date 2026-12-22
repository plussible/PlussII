#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto many = Shelf(pluss::make_series({1.0, 2.0, 3.0}));
  auto boxed_many = many.value();
  std::cout << std::boolalpha << boxed_many.defined() << " " << static_cast<int>(boxed_many.kind()) << "\n";

  try {
    auto bad = boxed_many.to_dbl();
  } catch (const pluss::Error& e) {
    std::cout << e.message();
  }
  return 0;
}
