#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto prefix = Shelf(pluss::make_note({"north-", "south-", "east-"}));
  auto base_name = Shelf(pluss::make_note({"store", "hub", "depot"}));

  auto forward = prefix.add(base_name);
  auto reflected = prefix.radd(base_name);
  std::cout << forward << "\n" << reflected;
  return 0;
}
