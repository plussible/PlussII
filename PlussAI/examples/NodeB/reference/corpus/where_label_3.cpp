#include <pluss/nlp.h>

#include <iostream>

namespace nlp = pluss::ai::nlp;

int main() {
  nlp::Doc market{.text = "Markets moved."}, bank{.text = "A bank reported earnings."}, plant{.text = "Orchids bloomed."};
  market.doc_label = "finance";
  bank.doc_labels = {{"finance", 0.92}, {"business", 0.73}};
  plant.doc_label = "science";
  const nlp::Chord chord({plant, market, bank});

  // The result is a Chord of its own: search it, and the original is unchanged.
  const nlp::Chord finance = chord.where_label("finance");
  std::cout << finance.search("bank").front().index << " in the result, " << chord.search("bank").front().index << " in the original\n";
  std::cout << chord.size() << "\n";
}
