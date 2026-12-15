#include <pluss/nlp.h>

#include <algorithm>
#include <iostream>
#include <string>
#include <utility>
#include <vector>

int main() {
  namespace nlp = pluss::ai::nlp;
  const std::vector<std::string> ids{"BIO-1", "BIO-2", "BIO-3", "BIO-4", "BIO-5", "BIO-6",
                                     "AST-1", "AST-2", "AST-3", "AST-4"};
  const std::vector<std::string> texts{
      "Protein folding predicts three dimensional structure from amino acid sequences.",
      "Amino acid contacts improve protein structure prediction and folding models.",
      "Cellular proteins adopt stable structures through folding pathways.",
      "Sequence alignment identifies conserved amino acid patterns in proteins.",
      "Molecular simulations estimate protein contacts and structural stability.",
      "Structural biology measures folding changes in protein complexes.",
      "Galaxy surveys measure stellar populations and redshift distributions.",
      "Stellar spectra reveal the chemical evolution of distant galaxies.",
      "A telescope survey maps galactic structure across the night sky.",
      "Redshift measurements locate galaxies in a large stellar survey.",
  };

  nlp::Workflow workflow{.lang = nlp::Language::English,
                         .stages = {nlp::stage::tokenize(), nlp::stage::lemmatize()}};
  const nlp::Chord library = nlp::Chord::from_texts(texts, workflow);

  nlp::embed::Embedder model({.width = 24, .window = 3, .negative_samples = 2,
                              .epochs = 12, .batch_size = 32, .seed = 17});
  const auto trained = model.learn(library.docs());
  if (!trained.ok()) { std::cerr << trained.message << '\n'; return 1; }
  const auto paper_vectors = library.embed(model);
  const auto query_doc = workflow.infer("amino acid protein folding structure");
  auto query_vector = model.embed(query_doc);
  if (!query_vector.ok()) { std::cerr << query_vector.status().message << '\n'; return 1; }

  std::vector<std::pair<std::size_t, double>> ranked;
  for (std::size_t i = 0; i < paper_vectors.size(); ++i)
    ranked.emplace_back(i, nlp::embed::Embedder::similarity(query_vector.value(), paper_vectors[i]));
  std::sort(ranked.begin(), ranked.end(), [](const auto& a, const auto& b) {
    return a.second == b.second ? a.first < b.first : a.second > b.second;
  });

  std::cout << "indexed_abstracts=" << library.size() << '\n';
  std::cout << "vector_width=" << paper_vectors.front().size() << '\n';
  std::cout << "top_papers=" << ids[ranked[0].first] << ","
            << ids[ranked[1].first] << '\n';
}
