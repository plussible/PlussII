#include <pluss/pluss.h>

#include <algorithm>
#include <filesystem>
#include <iostream>

using pluss::bundle::Locus;

int main() {
  std::filesystem::create_directories("empty");
  try {
    std::cout << Locus::read("empty").ntables() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "read: " << e.message() << "\n";
  }
  return 0;
}
