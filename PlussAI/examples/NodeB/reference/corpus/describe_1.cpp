#include <pluss/nlp.h>

#include <iostream>

namespace nlp = pluss::ai::nlp;

int main() {
  const nlp::Workflow lemmas{.stages = {nlp::stage::tokenize(), nlp::stage::sentencize(), nlp::stage::lemmatize()}};
  const auto chord = nlp::Chord::from_texts({"Cats ran. The cat runs!", "The dog runs."}, lemmas);

  const auto stats = chord.describe();

  std::cout << "documents " << stats.doc_count << "\n";
  std::cout << "sentences " << stats.sentence_count << "\n";
  std::cout << "terms " << stats.token_count << ", distinct " << stats.unique_term_count << "\n";
}
