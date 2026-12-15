#include <pluss/ml.h>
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
  const auto size = [](const pluss::ai::classic::SparseTripletMatrix& m) {
    std::cout << m.rows << " x " << m.cols << ", " << m.values.size(0) << " entries\n";
  };

  const auto matrix = chord.tfidf_sparse();

  size(matrix);
  std::cout << "rows    " << join(matrix.row_indices.items<std::int64_t>()) << "\n";
  std::cout << "columns " << join(matrix.column_indices.items<std::int64_t>()) << "\n";
  std::cout << "weights " << join(reals(matrix.values)) << "\n";
}
