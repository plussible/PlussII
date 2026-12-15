#include <pluss/nlp.h>

#include <iostream>
#include <string>
#include <vector>

namespace nlp = pluss::ai::nlp;

int main() {
  const nlp::Workflow words{.stages = {nlp::stage::tokenize()}};
  auto docs = words.infer(std::vector<std::string>{"Refund my order.", "Great service."});
  docs[0].doc_label = "complaint";
  nlp::Chord corpus(std::move(docs));
  std::cout << "complaints: " << corpus.where_label("complaint").size() << '\n';

  corpus.process(words);
  std::cout << "complaints after process: " << corpus.where_label("complaint").size() << '\n';
}
