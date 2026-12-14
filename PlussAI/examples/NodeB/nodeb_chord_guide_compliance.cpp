#include <pluss/nlp.h>

#include <iostream>
#include <string>
#include <vector>

int main() {
  namespace nlp = pluss::ai::nlp;
  struct Notice { std::string id, text; bool review; };
  const std::vector<Notice> notices{
      {"N-01", "Northstar reported an unusual payment to a supplier.", true},
      {"N-02", "Orion updated its annual procurement policy.", false},
      {"N-03", "The committee approved routine travel expenses.", false},
      {"N-04", "Northstar disclosed a delayed sanctions screening review.", true},
      {"N-05", "Orion flagged a supplier invoice for audit.", true},
      {"N-06", "The archive was refreshed after a software update.", false},
  };

  nlp::Workflow workflow{.lang = nlp::Language::English,
                         .stages = {nlp::stage::tokenize(), nlp::stage::sentencize()}};
  std::vector<std::string> texts;
  for (const auto& notice : notices) texts.push_back(notice.text);
  auto docs = workflow.infer(texts);
  for (std::size_t i = 0; i < docs.size(); ++i) {
    docs[i].doc_label = notices[i].review ? "review" : "routine";
    if (i != 2 && i != 5) docs[i].entities.push_back({0, 1, "ORG"});
  }
  const nlp::Chord corpus(std::move(docs));
  const auto organizations = corpus.where_entity("ORG");
  const auto review = corpus.where_label("review");

  std::cout << "notices=" << corpus.size() << '\n';
  std::cout << "organization_notices=" << organizations.size() << '\n';
  std::cout << "review_queue=" << review.size() << '\n';
  std::cout << "review_tfidf_rows=" << review.tfidf_sparse().rows << '\n';
  for (const auto& hit : corpus.search("supplier audit screening", {.top = 3}))
    std::cout << notices[static_cast<std::size_t>(hit.index)].id << '\n';
}
