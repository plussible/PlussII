#include <pluss/nlp.h>
#include <iostream>
#include <string>
#include <utility>
#include <vector>

namespace nlp = pluss::ai::nlp;

int example_from_texts_1() {
  nlp::Workflow wf{.stages = {nlp::stage::tokenize()}};
  const auto corpus = nlp::Chord::from_texts({"Cats run.", "Dogs rest."}, wf);
  std::cout << corpus.size() << " " << corpus.at(0).tokens.front().orth << "\n";
  return 0;
}

int example_from_texts_2() {
  nlp::Workflow wf{.stages = {nlp::stage::tokenize(), nlp::stage::sentencize()}};
  const auto corpus = nlp::Chord::from_texts({"One. Two."}, wf);
  std::cout << corpus.at(0).sentences.size() << "\n";
  return 0;
}

int example_from_texts_3() {
  nlp::Workflow wf{.stages = {nlp::stage::tokenize()}};
  const auto corpus = nlp::Chord::from_texts({}, wf);
  std::cout << corpus.empty() << " " << corpus.search("cat").size() << "\n";
  return 0;
}

int example_size_1() {
  nlp::Chord corpus;
  std::cout << corpus.size() << "\n";
  return 0;
}

int example_size_2() {
  nlp::Chord corpus({nlp::Doc{.text = "one"}, nlp::Doc{.text = "two"}});
  std::cout << corpus.size() << "\n";
  return 0;
}

int example_size_3() {
  nlp::Chord corpus;
  corpus.append("first").append("second");
  std::cout << corpus.size() << "\n";
  return 0;
}

int example_empty_1() {
  nlp::Chord corpus;
  std::cout << corpus.empty() << "\n";
  return 0;
}

int example_empty_2() {
  nlp::Chord corpus;
  corpus.append("");
  std::cout << corpus.empty() << " " << corpus.size() << "\n";
  return 0;
}

int example_empty_3() {
  nlp::Chord corpus;
  corpus.append("text"); corpus.clear();
  std::cout << corpus.empty() << "\n";
  return 0;
}

int example_at_1() {
  nlp::Chord corpus; corpus.append("alpha").append("beta");
  std::cout << corpus.at(0).text << "\n";
  return 0;
}

int example_at_2() {
  nlp::Chord corpus; corpus.append("alpha").append("beta");
  std::cout << corpus.at(corpus.size() - 1).text << "\n";
  return 0;
}

int example_at_3() {
  nlp::Chord corpus; corpus.append("alpha");
  try { (void)corpus.at(-1); }
  catch (const pluss::Error&) { std::cout << "invalid index\n"; }
  return 0;
}

int example_docs_1() {
  nlp::Chord corpus; corpus.append("alpha").append("beta");
  for (const auto& doc : corpus.docs()) std::cout << doc.text << "\n";
  return 0;
}

int example_docs_2() {
  nlp::Workflow wf{.stages = {nlp::stage::tokenize()}};
  const auto corpus = nlp::Chord::from_texts({"one two", "three"}, wf);
  std::cout << nlp::vectorize::describe(corpus.docs()).doc_count << "\n";
  return 0;
}

int example_docs_3() {
  nlp::Workflow wf{.stages = {nlp::stage::tokenize()}};
  const auto corpus = nlp::Chord::from_texts({"red blue"}, wf);
  std::cout << corpus.docs().front().tokens.size() << "\n";
  return 0;
}

int example_append_1() {
  nlp::Chord corpus; corpus.append("Options hedge risk.");
  std::cout << corpus.search("hedge").size() << "\n";
  return 0;
}

int example_append_2() {
  nlp::Doc doc; doc.text = "finance note"; doc.doc_label = "finance";
  nlp::Chord corpus; corpus.append(std::move(doc));
  std::cout << corpus.where_label("finance").size() << "\n";
  return 0;
}

int example_append_3() {
  nlp::Chord corpus; corpus.append("first").append("second");
  std::cout << corpus.size() << " " << corpus.at(1).text << "\n";
  return 0;
}

int example_process_1() {
  nlp::Chord corpus; corpus.append("red blue");
  nlp::Workflow wf{.stages = {nlp::stage::tokenize()}}; corpus.process(wf);
  std::cout << corpus.at(0).tokens.size() << "\n";
  return 0;
}

int example_process_2() {
  nlp::Chord corpus; corpus.append("First. Second.");
  nlp::Workflow wf{.stages = {nlp::stage::tokenize(), nlp::stage::sentencize()}}; corpus.process(wf);
  std::cout << corpus.at(0).sentences.size() << "\n";
  return 0;
}

int example_process_3() {
  nlp::Chord corpus; nlp::Workflow wf{.stages = {nlp::stage::tokenize()}};
  corpus.process(wf);
  std::cout << corpus.empty() << "\n";
  return 0;
}

int example_clear_1() {
  nlp::Chord corpus; corpus.append("old"); corpus.clear();
  std::cout << corpus.size() << "\n";
  return 0;
}

int example_clear_2() {
  nlp::Chord corpus; corpus.append("old term"); corpus.clear();
  std::cout << corpus.search("term").size() << "\n";
  return 0;
}

int example_clear_3() {
  nlp::Chord corpus; corpus.append("old"); corpus.clear(); corpus.append("new");
  std::cout << corpus.at(0).text << " " << corpus.search("old").size() << "\n";
  return 0;
}

int example_search_1() {
  nlp::Chord corpus; corpus.append("risk and options").append("botany");
  const auto hits = corpus.search("RISK");
  std::cout << hits.size() << " " << hits.front().index << "\n";
  return 0;
}

int example_search_2() {
  nlp::Chord corpus; corpus.append("alpha").append("alpha").append("alpha");
  const auto hits = corpus.search("alpha", {.top = 2});
  std::cout << hits[0].index << " " << hits[1].index << "\n";
  return 0;
}

int example_search_3() {
  nlp::Chord corpus; corpus.append("alpha");
  std::cout << corpus.search("alpha", {.min_score = 100.0}).size() << "\n";
  return 0;
}

int example_where_label_1() {
  nlp::Doc a; a.text = "market"; a.doc_label = "finance";
  nlp::Doc b; b.text = "forest"; b.doc_label = "science";
  const nlp::Chord corpus({a, b});
  std::cout << corpus.where_label("finance").at(0).text << "\n";
  return 0;
}

int example_where_label_2() {
  nlp::Doc doc; doc.text = "report"; doc.doc_labels = {{"finance", 0.8}, {"business", 0.6}};
  const nlp::Chord corpus({doc});
  std::cout << corpus.where_label("business").size() << "\n";
  return 0;
}

int example_where_label_3() {
  nlp::Doc doc; doc.text = "report"; doc.doc_label = "finance";
  const nlp::Chord corpus({doc});
  std::cout << corpus.where_label("sports").empty() << "\n";
  return 0;
}

int example_where_entity_1() {
  nlp::Workflow wf{.stages = {nlp::stage::tokenize()}};
  auto docs = wf.infer(std::vector<std::string>{"Acme grows.", "Trees grow."});
  docs[0].entities.push_back({0, 1, "ORG"});
  const nlp::Chord corpus(std::move(docs));
  std::cout << corpus.where_entity("ORG").at(0).text << "\n";
  return 0;
}

int example_where_entity_2() {
  nlp::Workflow wf{.stages = {nlp::stage::tokenize()}};
  auto docs = wf.infer(std::vector<std::string>{"Alice and Bob"});
  docs[0].entities = {{0, 1, "PERSON"}, {2, 3, "PERSON"}};
  const nlp::Chord corpus(std::move(docs));
  std::cout << corpus.where_entity("PERSON").size() << "\n";
  return 0;
}

int example_where_entity_3() {
  nlp::Doc doc; doc.text = "plain text";
  const nlp::Chord corpus({doc});
  std::cout << corpus.where_entity("LOCATION").empty() << "\n";
  return 0;
}

int example_describe_1() {
  nlp::Chord corpus; corpus.append("red blue").append("green");
  std::cout << corpus.describe().doc_count << "\n";
  return 0;
}

int example_describe_2() {
  nlp::Workflow wf{.stages = {nlp::stage::tokenize()}};
  const auto corpus = nlp::Chord::from_texts({"red blue", "green"}, wf);
  std::cout << corpus.describe().token_count << "\n";
  return 0;
}

int example_describe_3() {
  nlp::Chord corpus; corpus.append("red blue").append("red green");
  std::cout << corpus.describe().unique_term_count << "\n";
  return 0;
}

int example_tfidf_sparse_1() {
  nlp::Chord corpus; corpus.append("red blue").append("red green");
  const auto matrix = corpus.tfidf_sparse();
  std::cout << matrix.rows << " " << matrix.cols << "\n";
  return 0;
}

int example_tfidf_sparse_2() {
  nlp::Chord corpus; corpus.append("red blue").append("red green");
  const auto matrix = corpus.tfidf_sparse({.min_document_frequency = 2});
  std::cout << matrix.rows << " " << matrix.cols << "\n";
  return 0;
}

int example_tfidf_sparse_3() {
  nlp::Chord corpus; corpus.append("red blue").append("red green");
  try { (void)corpus.tfidf_sparse({.min_document_frequency = 3}); }
  catch (const pluss::Error&) { std::cout << "no surviving vocabulary\n"; }
  return 0;
}

int example_embed_1() {
  nlp::Workflow wf{.stages = {nlp::stage::tokenize()}};
  const auto corpus = nlp::Chord::from_texts({"red blue", "blue green"}, wf);
  nlp::embed::Embedder model({.width = 4, .epochs = 1, .seed = 7});
  if (!model.learn(corpus.docs()).ok()) return 1;
  std::cout << corpus.embed(model).size() << "\n";
  return 0;
}

int example_embed_2() {
  nlp::Workflow wf{.stages = {nlp::stage::tokenize()}};
  const auto corpus = nlp::Chord::from_texts({"red blue", "blue green"}, wf);
  nlp::embed::Embedder model({.width = 6, .epochs = 1, .seed = 7});
  if (!model.learn(corpus.docs()).ok()) return 1;
  std::cout << corpus.embed(model).front().size() << "\n";
  return 0;
}

int example_embed_3() {
  nlp::Chord corpus; corpus.append("red blue");
  try { (void)corpus.embed(nlp::embed::Embedder{}); }
  catch (const pluss::Error&) { std::cout << "model not trained\n"; }
  return 0;
}

int main() {
  std::cout << "@@from_texts:1\n";
  if (example_from_texts_1() != 0) return 1;
  std::cout << "@@from_texts:2\n";
  if (example_from_texts_2() != 0) return 1;
  std::cout << "@@from_texts:3\n";
  if (example_from_texts_3() != 0) return 1;
  std::cout << "@@size:1\n";
  if (example_size_1() != 0) return 1;
  std::cout << "@@size:2\n";
  if (example_size_2() != 0) return 1;
  std::cout << "@@size:3\n";
  if (example_size_3() != 0) return 1;
  std::cout << "@@empty:1\n";
  if (example_empty_1() != 0) return 1;
  std::cout << "@@empty:2\n";
  if (example_empty_2() != 0) return 1;
  std::cout << "@@empty:3\n";
  if (example_empty_3() != 0) return 1;
  std::cout << "@@at:1\n";
  if (example_at_1() != 0) return 1;
  std::cout << "@@at:2\n";
  if (example_at_2() != 0) return 1;
  std::cout << "@@at:3\n";
  if (example_at_3() != 0) return 1;
  std::cout << "@@docs:1\n";
  if (example_docs_1() != 0) return 1;
  std::cout << "@@docs:2\n";
  if (example_docs_2() != 0) return 1;
  std::cout << "@@docs:3\n";
  if (example_docs_3() != 0) return 1;
  std::cout << "@@append:1\n";
  if (example_append_1() != 0) return 1;
  std::cout << "@@append:2\n";
  if (example_append_2() != 0) return 1;
  std::cout << "@@append:3\n";
  if (example_append_3() != 0) return 1;
  std::cout << "@@process:1\n";
  if (example_process_1() != 0) return 1;
  std::cout << "@@process:2\n";
  if (example_process_2() != 0) return 1;
  std::cout << "@@process:3\n";
  if (example_process_3() != 0) return 1;
  std::cout << "@@clear:1\n";
  if (example_clear_1() != 0) return 1;
  std::cout << "@@clear:2\n";
  if (example_clear_2() != 0) return 1;
  std::cout << "@@clear:3\n";
  if (example_clear_3() != 0) return 1;
  std::cout << "@@search:1\n";
  if (example_search_1() != 0) return 1;
  std::cout << "@@search:2\n";
  if (example_search_2() != 0) return 1;
  std::cout << "@@search:3\n";
  if (example_search_3() != 0) return 1;
  std::cout << "@@where_label:1\n";
  if (example_where_label_1() != 0) return 1;
  std::cout << "@@where_label:2\n";
  if (example_where_label_2() != 0) return 1;
  std::cout << "@@where_label:3\n";
  if (example_where_label_3() != 0) return 1;
  std::cout << "@@where_entity:1\n";
  if (example_where_entity_1() != 0) return 1;
  std::cout << "@@where_entity:2\n";
  if (example_where_entity_2() != 0) return 1;
  std::cout << "@@where_entity:3\n";
  if (example_where_entity_3() != 0) return 1;
  std::cout << "@@describe:1\n";
  if (example_describe_1() != 0) return 1;
  std::cout << "@@describe:2\n";
  if (example_describe_2() != 0) return 1;
  std::cout << "@@describe:3\n";
  if (example_describe_3() != 0) return 1;
  std::cout << "@@tfidf_sparse:1\n";
  if (example_tfidf_sparse_1() != 0) return 1;
  std::cout << "@@tfidf_sparse:2\n";
  if (example_tfidf_sparse_2() != 0) return 1;
  std::cout << "@@tfidf_sparse:3\n";
  if (example_tfidf_sparse_3() != 0) return 1;
  std::cout << "@@embed:1\n";
  if (example_embed_1() != 0) return 1;
  std::cout << "@@embed:2\n";
  if (example_embed_2() != 0) return 1;
  std::cout << "@@embed:3\n";
  if (example_embed_3() != 0) return 1;
}
