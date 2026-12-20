#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"city", Stream(pluss::make_note({"Accra", "Tema", "Accra", "Tema"}))},
      {"sales", Stream(pluss::make_series({10.0, 20.0, 30.0, 40.0}))},
  });
  std::cout << data.sql().execute("SELECT city, SUM(sales) AS total FROM df GROUP BY city ORDER BY city") << "\n";
  return 0;
}
