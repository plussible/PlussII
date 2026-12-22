#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto prefix = Shelf(pluss::make_note({"north-", "south-", "east-"}));
  auto base_name = Shelf(pluss::make_note({"store", "hub", "depot"}));
  auto out_concat = prefix.add(base_name);
  std::cout << out_concat; std::cout << "\n";
  return 0;
}
