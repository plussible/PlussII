#include <pluss/nlp.h>

#include <algorithm>
#include <iostream>
#include <string>
#include <utility>
#include <vector>

int main() {
  namespace nlp = pluss::ai::nlp;
  struct Paper { std::string id, abstract; };
  const std::vector<Paper> papers{
      {"BIO-1", "Protein folding predicts three dimensional structure from amino acid sequences."},
      {"BIO-2", "Amino acid contacts improve protein structure prediction and folding models."},
      {"BIO-3", "Cellular proteins adopt stable structures through folding pathways."},
      {"BIO-4", "Sequence alignment identifies conserved amino acid patterns in proteins."},
      {"BIO-5", "Molecular simulations estimate protein contacts and structural stability."},
      {"BIO-6", "Structural biology measures folding changes in protein complexes."},
      {"AST-1", "Galaxy surveys measure stellar populations and redshift distributions."},
      {"AST-2", "Stellar spectra reveal the chemical evolution of distant galaxies."},
      {"AST-3", "A telescope survey maps galactic structure across the night sky."},
      {"AST-4", "Redshift measurements locate galaxies in a large stellar survey."},
  };

  nlp::Workflow workflow{.lang = nlp::Language::English,
                         .stages = {nlp::stage::tokenize(), nlp::stage::lemmatize()}};
  std::vector<std::string> texts;
  for (const auto& paper : papers) texts.push_back(paper.abstract);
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
  std::cout << "top_papers=" << papers[ranked[0].first].id << ","
            << papers[ranked[1].first].id << '\n';
}
