#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto scores = Shelf(pluss::make_series({30.0, 10.0, 50.0, 20.0, 40.0}));
  auto labeled = scores.label().set(Shelf(pluss::make_note({"Ada", "Bo", "Cy", "Dee", "Evan"})));
  auto out2 = labeled.csmin();
  std::cout << out2.to_str();
  return 0;
}
