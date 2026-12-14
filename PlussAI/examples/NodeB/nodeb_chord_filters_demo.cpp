#include <pluss/nlp.h>

#include <iostream>
#include <vector>

int main() {
  namespace nlp = pluss::ai::nlp;

  nlp::Workflow workflow{.lang = nlp::Language::English,
                         .stages = {nlp::stage::tokenize()}};
  auto docs = workflow.infer(std::vector<std::string>{
      "Markets moved today.", "A bank announced earnings.",
      "A botanist studied orchids.",
  });
  docs[0].doc_label = "finance";
  docs[1].doc_labels = {{"finance", 0.92}, {"business", 0.73}};
  docs[1].entities = {{1, 2, "ORG"}};
  docs[2].doc_label = "science";

  nlp::Chord chord(std::move(docs));
  std::cout << "finance: " << chord.where_label("finance").size() << '\n';
  std::cout << "organizations: " << chord.where_entity("ORG").size() << '\n';
  std::cout << "science: " << chord.where_label("science").at(0).text << '\n';

  try {
    (void)chord.at(9);
  } catch (const pluss::Error&) {
    std::cout << "out-of-range access raised pluss::Error\n";
  }
  try {
    (void)chord.search("bank", {.k1 = 0.0});
  } catch (const pluss::Error&) {
    std::cout << "invalid search options raised pluss::Error\n";
  }
}
