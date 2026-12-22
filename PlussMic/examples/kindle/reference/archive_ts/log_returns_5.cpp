#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Archive;
using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Archive({
      Catalog({{"city", Stream(pluss::make_note({"a", "b"}))}}),
  });
  try {
    std::cout << data.ts().log_returns(1) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "log_returns: " << e.message() << "\n";
  }
  return 0;
}
