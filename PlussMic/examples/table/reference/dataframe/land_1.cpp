#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto left = DataFrame({
      {"a", pluss::make_series({true, false, true}, pluss::ScalarType::Bool)},
      {"b", pluss::make_series({true, true, false}, pluss::ScalarType::Bool)},
  }, pluss::make_note({"p", "q", "r"}));

  std::cout << left; std::cout << "\n";
  auto right = DataFrame({
      {"a", pluss::make_series({true, true, false}, pluss::ScalarType::Bool)},
      {"b", pluss::make_series({false, true, true}, pluss::ScalarType::Bool)},
  }, pluss::make_note({"x", "y", "z"}));

  std::cout << right; std::cout << "\n";
  auto out = left.land(right);
  std::cout << out; std::cout << "\n";
  return 0;
}
