#include <pluss/nlp.h>

#include <iostream>

namespace nlp = pluss::ai::nlp;

int main() {
  const nlp::Chord::SearchOptions o;
  std::cout << "top " << o.top << ", k1 " << o.k1 << ", b " << o.b << ", min_score " << o.min_score << "\n";
}
