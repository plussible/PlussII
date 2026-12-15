#include <pluss/nlp.h>

#include <iostream>
#include <string>
#include <vector>

namespace nlp = pluss::ai::nlp;

int main() {
  // Keep your own identifiers in the same order as the documents.
  const std::vector<std::string> ids{"R-7", "R-9"};
  nlp::Chord chord;
  chord.append("margin call").append("rate decision");
  for (const auto& hit : chord.search("rate")) std::cout << ids[hit.index] << "\n";
}
