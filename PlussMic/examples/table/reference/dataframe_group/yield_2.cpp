#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto tx = DataFrame({
      {"account", Shelf(pluss::make_note({"A", "A", "B", "B"}))},
      {"date", Shelf(pluss::make_timeline({"2024-01-01", "2024-01-05",
                                            "2024-02-01", "2024-02-03"}))},
      {"amount", Shelf(pluss::make_series({10.0, 15.0, 20.0, 25.0}))},
  });

  auto grouped = tx.arrange({"account", "date"})
                   .group()
                   .by({"account"})
                   .yield();

  auto next_date = grouped.features("date").shift(-1);
  std::cout << grouped.assign({{"next_date", next_date}}).features({"account", "date", "next_date"});
  return 0;
}
