#include <pluss/pluss.h>

#include <algorithm>
#include <filesystem>
#include <iostream>

using pluss::bundle::Nexus;

int main() {
  std::filesystem::create_directories("empty");
  try {
    std::cout << Nexus::read("empty").size() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "read: " << e.message() << "\n";
  }
  return 0;
}
