#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto left = DataFrame({
      {"a", pluss::make_series({true, false, true}, pluss::ScalarType::Bool)},
      {"b", pluss::make_series({true, true, false}, pluss::ScalarType::Bool)},
  }, pluss::make_note({"p", "q", "r"}));

  auto right = DataFrame({
      {"a", pluss::make_series({false, false, false}, pluss::ScalarType::Bool)},
      {"b", pluss::make_series({false, false, true}, pluss::ScalarType::Bool)},
  }, pluss::make_note({"x", "y", "z"}));

  auto out = left.ror(right);
  std::cout << out; std::cout << "\n";
  return 0;
}
