#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto frame = DataFrame({{"v", Shelf(pluss::make_series({3, 5, 8, 13}))}})
      .labels().set(Shelf(pluss::make_note({"A", "B", "B", "D"})));
  std::vector<std::string_view> wanted{"D", "B"};
  auto from_range = frame.case_study().labels(
      wanted);
  std::cout << from_range; std::cout << "\n";
  return 0;
}
