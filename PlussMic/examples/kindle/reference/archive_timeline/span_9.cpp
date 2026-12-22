#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Archive;

int main() {
  const Archive data;
  try {
    std::cout << data.tl().span(pluss::make_timeline({"2024-01-01T00:00:00Z"}), pluss::table::TimeUnit::Days) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "span: " << e.message() << "\n";
  }
  return 0;
}
