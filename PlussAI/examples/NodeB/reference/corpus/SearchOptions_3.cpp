#include <pluss/nlp.h>

#include <iostream>
#include <string>

namespace nlp = pluss::ai::nlp;

int main() {
  // One options object reused across queries.
  nlp::Chord chord;
  chord.append("risk and return").append("risk risk risk").append("return on capital");
  const nlp::Chord::SearchOptions strict{.top = 1, .b = 0.0};
  for (const std::string query : {"risk", "return"}) {
    std::cout << query << " -> " << chord.search(query, strict).front().index << "\n";
  }
}
