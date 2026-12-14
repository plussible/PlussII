#include <pluss/nlp.h>

#include <iostream>

int main() {
  namespace nlp = pluss::ai::nlp;

  nlp::Chord chord;
  chord.append("Markets price risk daily.");
  chord.append("Models classify text.");
  std::cout << "initial risk matches: " << chord.search("risk").size() << '\n';

  chord.append("Risk risk and hedging drive options.");
  const auto hits = chord.search("risk", {.top = 2, .b = 0.5});
  std::cout << "top match: " << hits.front().index << '\n';
  std::cout << "matches returned: " << hits.size() << '\n';

  nlp::Workflow workflow{.lang = nlp::Language::English,
                         .stages = {nlp::stage::tokenize(), nlp::stage::sentencize()}};
  chord.process(workflow);
  std::cout << "processed tokens: " << chord.at(2).tokens.size() << '\n';
  std::cout << "risk matches after processing: " << chord.search("risk").size() << '\n';
}
