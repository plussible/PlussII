#include <pluss/nlp.h>

#include <iostream>

namespace nlp = pluss::ai::nlp;

// Splits text into words and sentences.
nlp::Workflow tokenizer() {
  return {.stages = {nlp::stage::tokenize(), nlp::stage::sentencize()}};
}

int main() {
  // No texts give an empty, usable Chord.
  const auto chord = nlp::Chord::from_texts({}, tokenizer());
  std::cout << chord.empty() << " " << chord.search("cat").size() << "\n";
}
