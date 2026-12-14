#include <pluss/nlp.h>

#include <iostream>
#include <vector>

int main() {
  namespace nlp = pluss::ai::nlp;

  nlp::Workflow workflow{.lang = nlp::Language::English,
                         .stages = {nlp::stage::tokenize(), nlp::stage::sentencize()}};
  auto docs = workflow.infer(std::vector<std::string>{
      "Options hedge risk in markets.",
      "Stocks and options trade in markets.",
      "Language models process text.",
  });
  docs[0].entities.push_back({0, 1, "FINANCE"});
  docs[1].entities.push_back({0, 1, "FINANCE"});
  nlp::Chord chord(std::move(docs));
  const auto finance = chord.where_entity("FINANCE");

  nlp::embed::Embedder model({.width = 8, .window = 2, .negative_samples = 2,
                              .epochs = 2, .batch_size = 16, .seed = 7});
  const auto trained = model.learn(chord.docs());
  if (!trained.ok()) {
    std::cerr << trained.message << '\n';
    return 1;
  }
  const auto vectors = chord.embed(model);

  std::cout << "finance documents: " << finance.size() << '\n';
  std::cout << "document vectors: " << vectors.size() << '\n';
  std::cout << "vector width: " << vectors.front().size() << '\n';
}
