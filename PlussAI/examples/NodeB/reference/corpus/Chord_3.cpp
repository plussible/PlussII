#include <pluss/nlp.h>

#include <iostream>

namespace nlp = pluss::ai::nlp;

int main() {
  // A Chord is a value: a copy can grow on its own.
  nlp::Chord first;
  first.append("alpha");
  nlp::Chord second = first;
  second.append("beta");

  std::cout << first.size() << " " << second.size() << "\n";
}
