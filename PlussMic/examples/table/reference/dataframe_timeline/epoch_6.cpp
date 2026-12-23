#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto events = DataFrame(
      {{"ts", Shelf(pluss::make_timeline({
            "1970-01-01T00:00:00Z",
            "2024-01-01T00:00:10Z",
        }))}});
  DataFrame bad;
  try {
    auto out = bad.tl().epoch(TimeUnit::Seconds);
  } catch (const pluss::Error& e) {
    std::cout << "epoch: " << e.message() << "\n";
  }
  return 0;
}
