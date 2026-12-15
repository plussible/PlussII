#include <pluss/nlp.h>

#include <iostream>
#include <string>
#include <vector>

namespace nlp = pluss::ai::nlp;

int main() {
  const std::vector<std::string> ids{"A-1", "B-2", "C-3"};
  nlp::Chord corpus;
  corpus.append("orchid care").append("margin call").append("margin report");
  nlp::Chord recent;
  recent.append(corpus.at(1)).append(corpus.at(2));

  // A hit's index is a position in the Chord you searched.
  const auto hit = recent.search("report").front();
  std::cout << "position " << hit.index << " in the subset\n";
  std::cout << "wrong id: " << ids[hit.index] << '\n';

  const std::vector<std::string> recent_ids{ids[1], ids[2]};
  std::cout << "right id: " << recent_ids[hit.index] << '\n';
}
