#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;

int main() {
  const Registry data;
  try {
    std::cout << data.scan(pluss::table::ScanStatistic::Sum) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "scan: " << e.message() << "\n";
  }
  return 0;
}
