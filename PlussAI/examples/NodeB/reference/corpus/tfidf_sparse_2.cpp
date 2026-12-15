#include <pluss/ml.h>
#include <pluss/nlp.h>

#include <iostream>

namespace nlp = pluss::ai::nlp;

int main() {
  const nlp::Workflow lemmas{.stages = {nlp::stage::tokenize(), nlp::stage::sentencize(), nlp::stage::lemmatize()}};
  const auto chord = nlp::Chord::from_texts({"Cats ran. The cat runs!", "The dog runs."}, lemmas);
  const auto size = [](const pluss::ai::classic::SparseTripletMatrix& m) {
    std::cout << m.rows << " x " << m.cols << ", " << m.values.size(0) << " entries\n";
  };

  // How the vocabulary is learned.
  size(chord.tfidf_sparse());
  size(chord.tfidf_sparse({.max_features = 3}));
  size(chord.tfidf_sparse({.min_document_frequency = 2}));
  size(chord.tfidf_sparse({.min_ngram = 1, .max_ngram = 2}));
  size(chord.tfidf_sparse({.min_ngram = 2, .max_ngram = 2}));
  size(chord.tfidf_sparse({.keep_punct = true}, {.skip_punct = false}));
}
