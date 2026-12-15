#include <pluss/nlp.h>

#include <iostream>
#include <string>
#include <vector>

namespace nlp = pluss::ai::nlp;

int main() {
  nlp::Chord corpus;
  corpus.append("Orion hired Ada.").append("Orion opened an office.");
  std::cout << "tokens: " << corpus.at(0).tokens.size() << ", ORG documents: " << corpus.where_entity("ORG").size() << '\n';

  // process adds what the workflow produces: tokens, but no entities without a stage that finds them.
  corpus.process({.stages = {nlp::stage::tokenize()}});
  std::cout << "tokens: " << corpus.at(0).tokens.size() << ", ORG documents: " << corpus.where_entity("ORG").size() << '\n';
}
