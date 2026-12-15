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
  // From documents a workflow has prepared, with labels of your own.
  auto docs = tokenizer().infer(std::vector<std::string>{"Banks raised rates.", "Orchids bloomed."});
  docs[0].doc_label = "finance";
  docs[1].doc_label = "nature";
  const nlp::Chord chord(std::move(docs));

  std::cout << chord.where_label("finance").at(0).text << "\n";
  std::cout << chord.describe().token_count << " terms\n";
}
