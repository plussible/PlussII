#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({{"when", Stream(pluss::make_note({"2024-05-01", "2023-01-02"}))}}).cast().timeline();
  std::cout << data.tl().weekday_name() << "\n";
  return 0;
}
