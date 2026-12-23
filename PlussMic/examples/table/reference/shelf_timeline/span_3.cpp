#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto self_ts = Shelf(pluss::make_timeline({"2024-02-01T00:00:00Z"}));
  auto other_ts = Shelf(pluss::make_timeline({"2024-01-01T00:00:00Z"}));

  std::cout << self_ts.tl().span(other_ts, TimeUnit::Days);

  TimelineSpanOptions unsigned_opts;
  unsigned_opts.unit = TimeUnit::Days;
  unsigned_opts.signed_result = false;
  std::cout << self_ts.tl().span(other_ts, unsigned_opts);
  return 0;
}
