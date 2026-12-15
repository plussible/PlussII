#include <pluss/nlp.h>

#include <iostream>

namespace nlp = pluss::ai::nlp;

// Splits text into words and sentences.
nlp::Workflow tokenizer() {
  return {.stages = {nlp::stage::tokenize(), nlp::stage::sentencize()}};
}

int main() {
  // Hand the whole batch to a function that takes a list of documents.
  const auto chord = nlp::Chord::from_texts({"Cats run.", "Dogs run."}, tokenizer());
  const auto stats = nlp::vectorize::describe(chord.docs());
  std::cout << stats.doc_count << " documents, " << stats.token_count << " tokens\n";
}
