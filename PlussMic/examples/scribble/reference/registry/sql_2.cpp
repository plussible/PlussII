#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"city", Slot(pluss::make_note({"Accra", "Tema", "Accra", "Tema"}))},
      {"sales", Slot(pluss::make_series({10.0, 20.0, 30.0, 40.0}))},
  });
  std::cout << data.sql().execute("SELECT city, SUM(sales) AS total FROM df GROUP BY city ORDER BY city") << "\n";
  return 0;
}
