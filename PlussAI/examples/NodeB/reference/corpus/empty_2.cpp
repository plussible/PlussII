#include <pluss/nlp.h>

#include <iostream>

namespace nlp = pluss::ai::nlp;

int main() {
  // A document with no text is still a document.
  nlp::Chord chord;
  chord.append("");
  std::cout << chord.empty() << " " << chord.size() << "\n";
}
