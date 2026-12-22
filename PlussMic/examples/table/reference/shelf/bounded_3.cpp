#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto scores = Shelf(pluss::make_series({10.0, 20.0, 30.0, 40.0, 50.0}));
  Shelf bad;
  try {
    auto out = bad.bounded(
        [](std::int64_t size, const WindowOptions&) {
          std::vector<std::int64_t> starts(static_cast<std::size_t>(size), 0);
          std::vector<std::int64_t> ends;
          ends.reserve(static_cast<std::size_t>(size));
          for (std::int64_t row = 0; row < size; ++row) {
            ends.push_back(row + 1);
          }
          return std::pair{std::move(starts), std::move(ends)};
        },
        WindowStatistic::Mean);
  } catch (const pluss::Error& e) {
    std::cout << "bounded: " << e.message() << "\n";
  }
  return 0;
}
