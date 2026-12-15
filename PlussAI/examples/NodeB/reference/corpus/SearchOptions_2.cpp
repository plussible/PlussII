#include <pluss/nlp.h>

#include <iostream>

namespace nlp = pluss::ai::nlp;

int main() {
  nlp::Chord chord;
  for (int i = 0; i < 15; ++i) chord.append("risk report");
  std::cout << chord.search("risk").size() << " by default, " << chord.search("risk", {.top = 100}).size() << " with top 100\n";
}
