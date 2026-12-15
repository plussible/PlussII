#include <pluss/nlp.h>

#include <iostream>

namespace nlp = pluss::ai::nlp;

int main() {
  // Without a workflow the words come from the raw text, and no sentences are known.
  nlp::Chord chord;
  chord.append("Cats ran. The cat runs!");

  const auto stats = chord.describe();
  std::cout << stats.token_count << " terms, " << stats.sentence_count << " sentences\n";
}
