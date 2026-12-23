#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto sub = Shelf(pluss::make_timeline({"2024-01-31T09:15:30.123456789Z"}));
  auto out2 = sub.tl().fmt("%Y-%m-%dT%H:%M:%S.%f%z");
  std::cout << out2; std::cout << "\n";
  return 0;
}
