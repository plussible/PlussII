#include <pluss/nlp.h>

#include <iostream>

namespace nlp = pluss::ai::nlp;

// Splits text into words and sentences.
nlp::Workflow tokenizer() {
  return {.stages = {nlp::stage::tokenize(), nlp::stage::sentencize()}};
}

int main() {
  // Processing starts again from the text: labels added by hand are lost.
  nlp::Doc doc{.text = "Rates rose."};
  doc.doc_label = "finance";
  nlp::Chord chord({doc});

  chord.process(tokenizer());
  std::cout << "finance documents: " << chord.where_label("finance").size() << "\n";
}
