#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto this_run = DataFrame({
      {"x", Shelf(pluss::make_series({1.0, 2.0, 3.0, 4.0}))},
      {"y", Shelf(pluss::make_series({2.0, 4.0, 6.0, 8.0}))},
  });
  auto disjoint = DataFrame({
      {"z", Shelf(pluss::make_series({1.0, 2.0, 3.0, 4.0}))},
  });

  try {
    auto out = this_run.corr_with(disjoint);
  } catch (const pluss::Error& e) {
    std::string msg(e.message());
    std::cout << msg.substr(0, msg.find('\n')) << "\n";
  }

  try {
    std::array<DataFrame, 0> empty_peers{};
    auto out = this_run.corr_with(empty_peers);
  } catch (const pluss::Error& e) {
    std::string msg(e.message());
    std::cout << msg.substr(0, msg.find('\n')) << "\n";
  }
  return 0;
}
