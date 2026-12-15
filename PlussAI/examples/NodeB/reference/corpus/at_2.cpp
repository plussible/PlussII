#include <pluss/nlp.h>

#include <iostream>
#include <string>
#include <utility>
#include <vector>

namespace nlp = pluss::ai::nlp;

// Splits text into words and sentences.
nlp::Workflow tokenizer() {
  return {.stages = {nlp::stage::tokenize(), nlp::stage::sentencize()}};
}

int main() {
  // The stored document keeps its annotations.
  auto docs = tokenizer().infer(std::vector<std::string>{"Banks raised rates."});
  docs[0].doc_label = "finance";
  const nlp::Chord chord(std::move(docs));

  const nlp::Doc& doc = chord.at(0);
  std::cout << doc.doc_label << ", " << doc.tokens.size() << " tokens, first " << doc.tokens.front().orth << "\n";
}
