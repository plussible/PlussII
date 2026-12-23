#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto untimed = DataFrame(
      {{"value", Shelf(pluss::make_series({30.0, 10.0, 20.0}))}});

  try {
    auto out = untimed.ts().sort();
  } catch (const pluss::Error& e) {
    std::string msg(e.message());
    std::cout << msg.substr(0, msg.find('\n')) << "\n";
  }
  return 0;
}
