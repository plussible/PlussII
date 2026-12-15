#include <pluss/nlp.h>

#include <iostream>

namespace nlp = pluss::ai::nlp;

// Splits text into words and sentences.
nlp::Workflow tokenizer() {
  return {.stages = {nlp::stage::tokenize(), nlp::stage::sentencize()}};
}

int main() {
  const auto chord = nlp::Chord::from_texts(
      {"Stocks trade in markets.", "Options trade in markets.", "Orchids grow in shade.", "Ferns grow in shade."},
      tokenizer());

  nlp::embed::Embedder model({.width = 8, .window = 2, .negative_samples = 2, .epochs = 40, .batch_size = 16, .seed = 7});
  if (!model.learn(chord.docs()).ok()) return 1;

  // Vectors compare documents by the words around their words.
  const auto v = chord.embed(model);
  std::cout << "first with second " << nlp::embed::Embedder::similarity(v[0], v[1]) << "\n";
  std::cout << "first with third  " << nlp::embed::Embedder::similarity(v[0], v[2]) << "\n";
}
