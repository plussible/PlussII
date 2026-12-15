#include <pluss/nlp.h>

#include <iostream>

namespace nlp = pluss::ai::nlp;

int main() {
  const nlp::Chord nothing;
  try {
    (void)nothing.tfidf_sparse();
  } catch (const pluss::Error& e) {
    std::cout << e.message() << "\n";
  }
}
