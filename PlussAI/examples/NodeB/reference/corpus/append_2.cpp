#include <pluss/nlp.h>

#include <iostream>
#include <utility>

namespace nlp = pluss::ai::nlp;

// Splits text into words and sentences.
nlp::Workflow tokenizer() {
  return {.stages = {nlp::stage::tokenize(), nlp::stage::sentencize()}};
}

int main() {
  // Appending a Doc keeps what it carries; appending text stores the text alone.
  nlp::Doc prepared = tokenizer().infer("Checkout times out.");
  prepared.doc_label = "urgent";

  nlp::Chord chord;
  chord.append(std::move(prepared)).append("Search is slow.");

  for (const auto& doc : chord.docs()) {
    std::cout << "label '" << doc.doc_label << "', " << doc.tokens.size() << " tokens\n";
  }
}
