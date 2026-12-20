#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;

int main() {
  Catalog data;
  try {
    data.save_streams("catalog_streams_none");
  } catch (const pluss::Error& e) {
    std::cout << "save_streams: " << e.message() << "\n";
  }
  return 0;
}
