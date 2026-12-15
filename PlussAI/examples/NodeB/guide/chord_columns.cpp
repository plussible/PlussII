#include <pluss/nlp.h>

#include <iostream>
#include <string>
#include <vector>

namespace nlp = pluss::ai::nlp;

int main() {
  const nlp::Workflow words{.stages = {nlp::stage::tokenize()}};
  const auto old_docs = words.infer(std::vector<std::string>{"rates rose", "rates fell"});
  const auto new_docs = words.infer(std::vector<std::string>{"oil jumped sharply today"});

  // Each call to tfidf_sparse learns its own columns.
  std::cout << "old " << nlp::Chord(old_docs).tfidf_sparse().cols << " columns, new "
            << nlp::Chord(new_docs).tfidf_sparse().cols << " columns\n";

  // A Mapper learns once and keeps the columns.
  nlp::vectorize::Mapper mapper;
  if (!mapper.learn(old_docs).ok()) return 1;
  std::cout << "old " << mapper.tfidf_sparse(old_docs).value().cols << " columns, new "
            << mapper.tfidf_sparse(new_docs).value().cols << " columns\n";
}
