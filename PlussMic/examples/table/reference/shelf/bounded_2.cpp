#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto scores = Shelf(pluss::make_series({10.0, 20.0, 30.0, 40.0, 50.0}));
  auto out2 = scores.bounded(
      [](std::int64_t size, const WindowOptions&) {
        std::vector<std::int64_t> starts;
        std::vector<std::int64_t> ends;
        starts.reserve(static_cast<std::size_t>(size));
        ends.reserve(static_cast<std::size_t>(size));
        for (std::int64_t row = 0; row < size; ++row) {
          starts.push_back(std::max<std::int64_t>(0, row - 1));
          ends.push_back(row + 1);
        }
        return std::pair{std::move(starts), std::move(ends)};
      },
      WindowStatistic::Mean,
      WindowOptions{.min_count = 2});
  std::cout << out2; std::cout << "\n";
  return 0;
}
