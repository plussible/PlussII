#include <pluss/nlp.h>

#include <iostream>

namespace nlp = pluss::ai::nlp;

int main() {
  const nlp::Workflow lemmas{.stages = {nlp::stage::tokenize(), nlp::stage::sentencize(), nlp::stage::lemmatize()}};
  const auto chord = nlp::Chord::from_texts({"Cats ran. The cat runs!", "The dog runs."}, lemmas);
  const auto show = [](const nlp::vectorize::CorpusStats& s) {
    std::cout << s.doc_count << " documents, " << s.token_count << " terms, " << s.unique_term_count << " distinct\n";
  };

  show(chord.describe());
  show(chord.describe({.use_lemmas = false}));
  show(chord.describe({.skip_punct = false}));
}
