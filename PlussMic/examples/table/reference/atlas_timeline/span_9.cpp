#include <pluss/pluss.h>

#include <iostream>

using pluss::table::Atlas;

int main() {
  const Atlas data;
  try {
    std::cout << data.tl().span(pluss::make_timeline({"2024-01-01T00:00:00Z"}), pluss::table::TimeUnit::Days).frame(0) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "span: " << e.message() << "\n";
  }
  return 0;
}
