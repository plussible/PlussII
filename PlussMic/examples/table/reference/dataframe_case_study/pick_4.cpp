#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto frame = DataFrame({
      {"region", Shelf(pluss::make_note({"West", "West", "East"}))},
      {"account", Shelf(pluss::make_note({"101", "102", "201"}))},
      {"sales", Shelf(pluss::make_series({3, 5, 8}))},
  }).labels().set({"region", "account"});
  auto west_102 = frame.case_study().pick(DataFrame::CasePick{
      .names = {"region", "account"},
      .values = {"West", "102"},
  });
  std::cout << west_102; std::cout << "\n";
  return 0;
}
