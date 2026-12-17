#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto one = Stream(pluss::make_series({2.0}));
  std::cout << "plain: " << one.std().to_dbl() << "\n";
  const auto result = one.std(pluss::table::StatisticOptions{});
  std::cout << "with options: " << (result.stream().nnull() == 1 ? "NULL" : "a value") << "\n";
  return 0;
}
