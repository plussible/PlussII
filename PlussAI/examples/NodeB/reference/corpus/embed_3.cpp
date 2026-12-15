#include <pluss/nlp.h>

#include <iostream>

namespace nlp = pluss::ai::nlp;

int main() {
  nlp::Chord chord;
  chord.append("Options hedge market risk.").append("Orchids need shade.");
  const nlp::embed::Embedder untrained;
  try {
    (void)chord.embed(untrained);
  } catch (const pluss::Error& e) {
    std::cout << e.message() << "\n";
  }
}
