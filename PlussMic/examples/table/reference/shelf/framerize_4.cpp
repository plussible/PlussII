#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto counts = Shelf(pluss::make_series({5.0, 3.0, 3.0, 2.0}))
                    .label().set(Shelf(pluss::make_note({"minutes", "branch", "runner", "status"})))
                    .name("ndistinct");
  Shelf bad;
  try {
    auto out = bad.framerize();
  } catch (const pluss::Error& e) {
    std::cout << "framerize: " << e.message() << "\n";
  }
  return 0;
}
