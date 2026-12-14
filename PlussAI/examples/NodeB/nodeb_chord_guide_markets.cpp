#include <pluss/nlp.h>

#include <iostream>
#include <string>
#include <vector>

int main() {
  namespace nlp = pluss::ai::nlp;
  struct Report { std::string id, text, desk; };
  const std::vector<Report> reports{
      {"R-101", "Options desks raised margin after volatility climbed.", "derivatives"},
      {"R-102", "A regional bank revised its lending forecast.", "macro"},
      {"R-103", "Futures traders hedged commodity exposure overnight.", "derivatives"},
      {"R-104", "The exchange reported an options margin shortfall.", "derivatives"},
      {"R-105", "A central bank held interest rates steady.", "macro"},
      {"R-106", "The data team refreshed the pricing dashboard.", "operations"},
      {"R-107", "Risk officers reviewed volatility limits for options.", "derivatives"},
      {"R-108", "Hiring increased across the technology sector.", "macro"},
  };

  std::vector<std::string> texts;
  texts.reserve(reports.size());
  for (const auto& report : reports) texts.push_back(report.text);
  nlp::Workflow workflow{.lang = nlp::Language::English,
                         .stages = {nlp::stage::tokenize(), nlp::stage::sentencize(),
                                    nlp::stage::lemmatize()}};
  auto docs = workflow.infer(texts);
  for (std::size_t i = 0; i < docs.size(); ++i) docs[i].doc_label = reports[i].desk;
  const nlp::Chord corpus(std::move(docs));

  std::cout << "reports=" << corpus.size() << '\n';
  std::cout << "derivatives=" << corpus.where_label("derivatives").size() << '\n';
  std::cout << "tfidf_rows=" << corpus.tfidf_sparse().rows << '\n';
  for (const auto& hit : corpus.search("options margin risk", {.top = 3})) {
    const auto i = static_cast<std::size_t>(hit.index);
    std::cout << reports[i].id << " [" << corpus.at(hit.index).doc_label << "]\n";
  }
}
