#include <pluss/nlp.h>

#include <iostream>
#include <string>
#include <vector>

namespace nlp = pluss::ai::nlp;

// Splits text into words and sentences.
nlp::Workflow tokenizer() {
  return {.stages = {nlp::stage::tokenize(), nlp::stage::sentencize()}};
}

int main() {
  // The workflow's stages decide which annotations every document gets.
  const std::vector<std::string> texts{"Rates rose. Markets fell."};
  const nlp::Workflow words{.stages = {nlp::stage::tokenize()}};

  std::cout << "tokenize only: " << nlp::Chord::from_texts(texts, words).at(0).sentences.size() << " sentences\n";
  std::cout << "with sentences: " << nlp::Chord::from_texts(texts, tokenizer()).at(0).sentences.size() << " sentences\n";
}
