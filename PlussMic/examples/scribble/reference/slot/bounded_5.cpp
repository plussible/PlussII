#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot::mix({1.5, "fig", 2.5});
  const pluss::table::WindowBoundsFn last_two = [](std::int64_t size, const pluss::table::WindowOptions&) {
    std::vector<std::int64_t> starts, ends;
    for (std::int64_t i = 0; i < size; ++i) {
      starts.push_back(i > 0 ? i - 1 : 0);
      ends.push_back(i + 1);
    }
    return std::make_pair(starts, ends);
  };
  std::cout << data.bounded(last_two, pluss::table::WindowStatistic::Mean, pluss::table::WindowOptions{}, pluss::scribble::Policy::series_only) << "\n";
  return 0;
}
