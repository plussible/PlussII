#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto forward_base = DataFrame(
      {{"ts", Shelf(pluss::make_timeline({"2024-01-01T23:00:00Z"}))}});
  auto backward_base = DataFrame(
      {{"ts", Shelf(pluss::make_timeline({"2024-01-02T01:00:00Z"}))}});

  auto forward_out = forward_base.tl().shift(3, "hours");
  std::cout << forward_out; std::cout << "\n";

  auto backward_out = backward_base.tl().shift(-3, "hours");
  std::cout << backward_out; std::cout << "\n";
  return 0;
}
