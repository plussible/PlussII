#include <pluss/pluss.h>

#include <iostream>

using pluss::bundle::Locus;

int main() {
  const auto policy = Locus::default_policy();
  std::cout << std::boolalpha << (policy.fill == pluss::kindle::FillPolicy::Null) << "\n";
  std::cout << std::boolalpha << (policy.fill_scalar.has_value()) << "\n";
  return 0;
}
