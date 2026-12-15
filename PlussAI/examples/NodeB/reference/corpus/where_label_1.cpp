#include <pluss/nlp.h>

#include <iostream>

namespace nlp = pluss::ai::nlp;

int main() {
  nlp::Doc market{.text = "Markets moved."}, bank{.text = "A bank reported earnings."}, plant{.text = "Orchids bloomed."};
  market.doc_label = "finance";
  bank.doc_labels = {{"finance", 0.92}, {"business", 0.73}};
  plant.doc_label = "science";
  const nlp::Chord chord({plant, market, bank});

  for (const auto& doc : chord.where_label("finance").docs()) std::cout << doc.text << "\n";
}
