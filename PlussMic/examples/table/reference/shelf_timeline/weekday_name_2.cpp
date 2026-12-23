#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto events = Shelf(pluss::make_timeline({
      "2024-01-31T09:15:30Z",
      "2024-02-29T23:45:00Z",
      "2024-07-06T14:00:00Z",
  }));
  Shelf bad;
  try {
    auto out = bad.tl().weekday_name();
  } catch (const pluss::Error& e) {
    std::cout << "weekday_name: " << e.message() << "\n";
  }
  return 0;
}
