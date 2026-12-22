#include <pluss/pluss.h>

#include <iostream>

using pluss::bundle::Locus;

int main() {
  const auto policy = Locus::default_policy();
  std::cout << std::boolalpha << (policy.align == pluss::kindle::Align::Outer) << "\n";
  std::cout << std::boolalpha << (policy.align_by == pluss::kindle::AlignBy::Label) << "\n";
  return 0;
}
