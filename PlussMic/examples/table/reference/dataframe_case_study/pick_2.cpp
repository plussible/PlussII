#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto frame = DataFrame({
      {"region", Shelf(pluss::make_note({"West", "West", "East"}))},
      {"account", Shelf(pluss::make_note({"101", "102", "201"}))},
      {"sales", Shelf(pluss::make_series({3, 5, 8}))},
  }).labels().set({"region", "account"});
  auto exact = frame.case_study().pick(
      DataFrame::CasePick{.key = {"East", "201"}});
  std::cout << exact; std::cout << "\n";
  return 0;
}
