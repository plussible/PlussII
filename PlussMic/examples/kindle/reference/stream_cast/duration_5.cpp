#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto spans = Stream(pluss::duration::nanos(std::vector<std::int64_t>{1'000'000'000LL, -90'000'000'000LL, 183'600'000'000'000LL}));
  const auto text = spans.cast().note();
  const auto back = text.cast().duration();
  std::cout << text.to_string() << "\n" << back.to_string() << "\n";
  std::cout << std::boolalpha << (back.to_string() == spans.to_string()) << "\n";
  return 0;
}
