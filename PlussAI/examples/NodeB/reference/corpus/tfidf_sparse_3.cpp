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

  // Which form of a word is a term, and whether case is folded.
  size(chord.tfidf_sparse({}, {.use_lemmas = true}));
  size(chord.tfidf_sparse({}, {.use_lemmas = false}));
  size(chord.tfidf_sparse({.lowercase = false}, {.use_lemmas = false}));
}
