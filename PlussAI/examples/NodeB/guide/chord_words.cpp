#include <pluss/nlp.h>

#include <iostream>
#include <string>
#include <vector>

namespace nlp = pluss::ai::nlp;

int main() {
  nlp::Chord corpus;
  corpus.append("Buying an option limits the loss.").append("Options were traded heavily.");

  // Search compares whole words; a plural is a different word.
  for (const std::string query : {"option", "options", "option options"}) {
    std::cout << '"' << query << "\": " << corpus.search(query).size() << " matches\n";
  }
}
