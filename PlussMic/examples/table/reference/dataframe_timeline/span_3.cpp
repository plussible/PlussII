#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto self  = DataFrame({{"ts", Shelf(pluss::make_timeline({"2024-02-01T00:00:00Z"}))}});
  auto other = DataFrame({{"ts", Shelf(pluss::make_timeline({"2024-01-01T00:00:00Z"}))}});
  std::cout << self; std::cout << "\n";
  std::cout << other; std::cout << "\n";

  auto signed_out = self.tl().span(other, TimeUnit::Days);
  std::cout << signed_out; std::cout << "\n";

  TimelineSpanOptions unsigned_opts;
  unsigned_opts.unit = TimeUnit::Days;
  unsigned_opts.signed_result = false;
  auto unsigned_out = self.tl().span(other, unsigned_opts);
  std::cout << unsigned_out; std::cout << "\n";
  return 0;
}
