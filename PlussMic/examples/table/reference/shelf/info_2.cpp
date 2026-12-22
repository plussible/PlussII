#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto scores = Shelf(pluss::make_series({10.0, 20.0, 30.0}));

  std::ostringstream captured;
  scores.info(captured);
  std::cout << "[" << captured.str() << "]";
  return 0;
}
