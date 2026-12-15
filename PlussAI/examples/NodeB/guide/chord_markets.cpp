#include <pluss/nlp.h>

#include <iostream>
#include <string>
#include <vector>

int main() {
  namespace nlp = pluss::ai::nlp;
  const std::vector<std::string> ids{"R-101", "R-102", "R-103", "R-104", "R-105", "R-106", "R-107", "R-108"};
  const std::vector<std::string> texts{
      "Options desks raised margin after volatility climbed.",
      "A regional bank revised its lending forecast.",
      "Futures traders hedged commodity exposure overnight.",
      "The exchange reported an options margin shortfall.",
      "A central bank held interest rates steady.",
      "The data team refreshed the pricing dashboard.",
      "Risk officers reviewed volatility limits for options.",
      "Hiring increased across the technology sector.",
  };

  const std::vector<std::string> desks{
      "derivatives", "macro", "derivatives", "derivatives", "macro", "operations", "derivatives", "macro"};

  nlp::Workflow workflow{.lang = nlp::Language::English,
                         .stages = {nlp::stage::tokenize(), nlp::stage::sentencize(),
                                    nlp::stage::lemmatize()}};
  auto docs = workflow.infer(texts);
  for (std::size_t i = 0; i < docs.size(); ++i) docs[i].doc_label = desks[i];
  const nlp::Chord corpus(std::move(docs));

  std::cout << "reports=" << corpus.size() << '\n';
  std::cout << "derivatives=" << corpus.where_label("derivatives").size() << '\n';
  std::cout << "tfidf_rows=" << corpus.tfidf_sparse().rows << '\n';
  for (const auto& hit : corpus.search("options margin risk", {.top = 3})) {
    const auto i = static_cast<std::size_t>(hit.index);
    std::cout << ids[i] << " [" << corpus.at(hit.index).doc_label << "]\n";
  }
}
