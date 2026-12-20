#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;

int main() {
  Catalog none;
  try {
    std::cout << none.tfidf("text") << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "tfidf: " << e.message() << "\n";
  }
  return 0;
}
