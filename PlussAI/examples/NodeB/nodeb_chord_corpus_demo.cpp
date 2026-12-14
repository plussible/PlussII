#include <pluss/nlp.h>

#include <iostream>
#include <vector>

int main() {
  namespace nlp = pluss::ai::nlp;

  nlp::Workflow workflow{
      .lang = nlp::Language::English,
      .stages = {nlp::stage::tokenize(), nlp::stage::sentencize()},
  };
  auto docs = workflow.infer(std::vector<std::string>{
      "Risk models price options.",
      "Neural models classify text.",
      "Options hedge market risk.",
  });
  docs[0].doc_label = "finance";
  docs[2].doc_label = "finance";
  nlp::Chord chord(std::move(docs));

  std::cout << "documents: " << chord.size() << '\n';
  std::cout << "finance documents: " << chord.where_label("finance").size() << '\n';
  std::cout << "TF-IDF rows: " << chord.tfidf_sparse().rows << '\n';
  for (const auto& hit : chord.search("hedge")) {
    std::cout << "match " << hit.index << ": " << chord.at(hit.index).text << '\n';
  }
}
