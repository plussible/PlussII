#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto one = Stream(pluss::make_series({2.0}));
  std::cout << "plain: " << one.std().to_dbl() << "\n";
  std::cout << "with options: " << one.std(pluss::table::StatisticOptions{}).to_dbl() << "\n";
  std::cout << "divided by n: " << one.std(false).to_dbl() << "\n";
  pluss::table::StatisticOptions options;
  options.min_count = 2;
  const auto result = one.std(options);
  std::cout << "two values wanted: " << (result.stream().nnull() == 1 ? "NULL" : "a value") << "\n";
  return 0;
}
