#include <pluss/pluss.h>

#include <algorithm>
#include <filesystem>
#include <iostream>

using pluss::bundle::Nexus;

int main() {
  try {
    const auto data = Nexus::load("nowhere");
  } catch (const pluss::Error& e) {
    std::cout << "load: " << e.message() << "\n";
  }
  return 0;
}
