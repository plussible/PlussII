#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  ShelfGroupOptions options;
  options.sort = true;

  auto values = Shelf(pluss::make_series({10.0, 20.0, 30.0}));
  auto key = Shelf(pluss::make_note({"b", "a", "b"}));

  auto out = values.group(options).by(key).agg({ShelfGroupSpec{"mean_val", GroupOp::Mean}});
  std::cout << out; std::cout << "\n";
  return 0;
}
