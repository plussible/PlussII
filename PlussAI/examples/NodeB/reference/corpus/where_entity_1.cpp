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
  auto docs = tokenizer().infer(std::vector<std::string>{"Orion hired Ada.", "Ada moved to Lima.", "It rained."});
  docs[0].entities = {{0, 1, "ORG"}, {2, 3, "PERSON"}};
  docs[1].entities = {{0, 1, "PERSON"}, {3, 4, "PLACE"}};
  const nlp::Chord chord(std::move(docs));

  for (const auto& doc : chord.where_entity("PERSON").docs()) std::cout << doc.text << "\n";
}
