#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto one = Slot(pluss::make_series({2.0}));
  std::cout << "plain: " << one.var().to_dbl() << "\n";
  std::cout << "with options: " << one.var(pluss::table::StatisticOptions{}).to_dbl() << "\n";
  std::cout << "divided by n: " << one.var(false).to_dbl() << "\n";
  pluss::table::StatisticOptions options;
  options.min_count = 2;
  const auto result = one.var(options);
  std::cout << "two values wanted: " << (result.is_null() ? "NULL" : "a value") << "\n";
  return 0;
}
