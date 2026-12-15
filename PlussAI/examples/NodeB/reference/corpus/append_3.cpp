#include <pluss/nlp.h>

#include <iostream>

namespace nlp = pluss::ai::nlp;

int main() {
  // Calls can be chained.
  nlp::Chord chord;
  chord.append("alpha").append("beta").append("gamma");
  std::cout << chord.size() << " " << chord.at(2).text << "\n";
}
