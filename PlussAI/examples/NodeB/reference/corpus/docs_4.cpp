#include <pluss/nlp.h>

#include <iostream>

namespace nlp = pluss::ai::nlp;

int main() {
  nlp::Chord chord;
  chord.append("Options hedge market risk.").append("Orchids need shade.");

  // On a temporary Chord the list is returned by value.
  for (const auto& doc : chord.where_label("").docs()) std::cout << doc.text << "\n";
}
