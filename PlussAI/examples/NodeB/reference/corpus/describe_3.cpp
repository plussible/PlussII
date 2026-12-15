#include <pluss/nlp.h>
#include <pluss/tils.h>

#include <iostream>
#include <string>
#include <vector>

namespace nlp = pluss::ai::nlp;

template <class T>
std::string join(const std::vector<T>& values) { return pluss::tils::OutputEngine::join(values, " "); }

// The values of a Series as doubles.
std::vector<double> reals(const pluss::Series& x) { return x.to(pluss::ScalarType::Float64).items<double>(); }

int main() {
  const nlp::Workflow lemmas{.stages = {nlp::stage::tokenize(), nlp::stage::sentencize(), nlp::stage::lemmatize()}};
  const auto chord = nlp::Chord::from_texts({"Cats ran. The cat runs!", "The dog runs."}, lemmas);

  // The vocabulary with the number of documents holding each term, and each document's counts.
  const auto stats = chord.describe();
  const auto frequency = reals(stats.document_frequency);
  for (std::int64_t i = 0; i < stats.unique_term_count; ++i) {
    std::cout << stats.vocabulary.at(i) << " " << frequency[i] << "\n";
  }
  std::cout << "terms per document: " << join(reals(stats.document_token_counts)) << "\n";
  std::cout << "distinct per document: " << join(reals(stats.document_unique_term_counts)) << "\n";
}
