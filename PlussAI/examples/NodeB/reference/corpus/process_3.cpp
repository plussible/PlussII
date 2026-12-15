#include <pluss/nlp.h>

#include <iostream>

namespace nlp = pluss::ai::nlp;

// Splits text into words and sentences.
nlp::Workflow tokenizer() {
  return {.stages = {nlp::stage::tokenize(), nlp::stage::sentencize()}};
}

int main() {
  nlp::Chord chord;
  chord.append("Options hedge market risk.").append("Orchids need shade.");

  // Search reads the text, so it finds the same documents before and after.
  std::cout << chord.search("risk").size() << "\n";
  chord.process(tokenizer());
  std::cout << chord.search("risk").size() << "\n";
}
