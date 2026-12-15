#include <pluss/nlp.h>

#include <iostream>

namespace nlp = pluss::ai::nlp;

// Splits text into words and sentences.
nlp::Workflow tokenizer() {
  return {.stages = {nlp::stage::tokenize(), nlp::stage::sentencize()}};
}

int main() {
  const auto chord = nlp::Chord::from_texts({"Cats chase mice.", "Dogs chase cats."}, tokenizer());

  std::cout << chord.size() << " documents\n";
  for (const auto& doc : chord.docs()) std::cout << doc.tokens.size() << " tokens: " << doc.text << "\n";
}
