#include <pluss/pluss.h>

#include <iostream>

using pluss::bundle::Locus;
using pluss::kindle::Archive;

int main() {
  const pluss::kindle::Archive archive;
  try {
    const auto data = Locus::from_archive(archive);
    std::cout << data.ntables() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "from_archive: " << e.message() << "\n";
  }
  return 0;
}
