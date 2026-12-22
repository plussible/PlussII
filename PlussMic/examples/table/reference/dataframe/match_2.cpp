#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto left = DataFrame({
      {"score", Shelf(pluss::make_series({88.0, 92.0, 79.0}))},
  }, Shelf(pluss::make_note({"a", "b", "c"})));
  auto right = DataFrame({
      {"score", Shelf(pluss::make_series({10.0, 20.0}))},
      {"bonus", Shelf(pluss::make_series({5.0, 8.0}))},
  }, Shelf(pluss::make_note({"b", "d"})));
  auto common = left.match(right, {.cases = FrameMatchRule::Common,
                                    .features = FrameMatchRule::Common});
  std::cout << common.left;
  std::cout << common.right;
  return 0;
}
