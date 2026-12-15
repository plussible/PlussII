#include <pluss/nlp.h>

#include <iostream>

namespace nlp = pluss::ai::nlp;

int main() {
  const nlp::Chord chord;
  std::cout << chord.docs().size() << "\n";
}
