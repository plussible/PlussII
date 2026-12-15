#include <pluss/nlp.h>

#include <iostream>

namespace nlp = pluss::ai::nlp;

int main() {
  nlp::Chord chord;
  std::cout << chord.size() << "\n";
  chord.append("first").append("second");
  std::cout << chord.size() << "\n";
}
