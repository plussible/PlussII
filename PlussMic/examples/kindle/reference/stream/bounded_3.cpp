#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}));
  const pluss::table::WindowBoundsFn last_two = [](std::int64_t size, const pluss::table::WindowOptions&) {
    std::vector<std::int64_t> starts, ends;
    for (std::int64_t i = 0; i < size; ++i) {
      starts.push_back(i > 0 ? i - 1 : 0);
      ends.push_back(i + 1);
    }
    return std::make_pair(starts, ends);
  };
  pluss::table::WindowOptions options;
  options.min_count = 2;
  std::cout << data.bounded(last_two, pluss::table::WindowStatistic::Sum, options).to_string() << "\n";
  return 0;
}
