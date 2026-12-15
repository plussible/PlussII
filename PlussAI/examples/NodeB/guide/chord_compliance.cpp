#include <pluss/nlp.h>

#include <iostream>
#include <string>
#include <vector>

int main() {
  namespace nlp = pluss::ai::nlp;
  const std::vector<std::string> ids{"N-01", "N-02", "N-03", "N-04", "N-05", "N-06"};
  const std::vector<std::string> texts{
      "Northstar reported an unusual payment to a supplier.",
      "Orion updated its annual procurement policy.",
      "The committee approved routine travel expenses.",
      "Northstar disclosed a delayed sanctions screening review.",
      "Orion flagged a supplier invoice for audit.",
      "The archive was refreshed after a software update.",
  };
  const std::vector<bool> needs_review{true, false, false, true, true, false};

  nlp::Workflow workflow{.lang = nlp::Language::English,
                         .stages = {nlp::stage::tokenize(), nlp::stage::sentencize()}};
  auto docs = workflow.infer(texts);
  for (std::size_t i = 0; i < docs.size(); ++i) {
    docs[i].doc_label = needs_review[i] ? "review" : "routine";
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
    std::cout << ids[static_cast<std::size_t>(hit.index)] << '\n';
}
