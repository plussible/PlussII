#include <pluss/nlp.h>

#include <iostream>

namespace nlp = pluss::ai::nlp;

int main() {
  nlp::Chord chord;
  chord.append("Options hedge market risk.").append("Orchids need shade.");
  chord.clear();
  try {
    (void)chord.at(0);
  } catch (const pluss::Error& e) {
    std::cout << e.message() << "\n";
  }
}
