#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Archive;
using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Archive({
      Catalog({{"d", Stream(pluss::make_note({"2024-01-31T09:15:30Z", "2024-02-29T00:00:00Z"}))}}),
  });
  std::cout << data.cast().timeline() << "\n";
  return 0;
}
