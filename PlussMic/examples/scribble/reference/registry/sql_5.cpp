#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"v", Slot(pluss::make_series({1.0, 2.0, 4.0, 8.0}))},
      {"w", Slot(pluss::make_series({10.0, 20.0, 30.0, 40.0}))},
  });
  try {
    std::cout << data.sql().execute("SELECT v FROM nope") << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "sql: " << e.message() << "\n";
  }
  return 0;
}
