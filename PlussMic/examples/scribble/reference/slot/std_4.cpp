#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto one = Slot(pluss::make_series({2.0}));
  std::cout << "plain: " << one.std().to_dbl() << "\n";
  const auto result = one.std(pluss::table::StatisticOptions{});
  std::cout << "with options: " << (result.is_null() ? "NULL" : "a value") << "\n";
  return 0;
}
