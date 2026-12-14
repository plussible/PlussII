# Building document applications with Chord

`pluss::ai::nlp::Chord` is the corpus surface for work that spans many annotated documents. This guide builds four complete applications: market-report retrieval, an incident queue, research-abstract discovery, and compliance screening. Each program starts with incoming records, runs or reuses an NLP workflow, constructs a Chord, performs a substantive corpus operation, and prints a result that was captured from the compiled program.

The examples use in-memory records so they can be copied and run without a data service. In a production program, the record vectors can come from a database, queue, or file reader; the Chord calls stay the same. A `Doc` owns each item's text and annotations, while a `Chord` owns the ordered batch and its lexical index. That separation lets you attach upstream labels or entity spans to a Doc without changing the behavior of `Workflow` or `Doc`.

## Choose the route through the API

| You have | Prepare with | Then use |
| --- | --- | --- |
| Raw text and a workflow | `Chord::from_texts(texts, workflow)` | Search and corpus statistics |
| Docs with labels or entity spans | `Chord(std::move(docs))` | `where_label`, `where_entity`, search |
| A growing feed of new records | `append(prepared_doc)` | Immediate indexed retrieval |
| A feature-learning task | `tfidf_sparse()` or a retained `vectorize::Mapper` | Sparse vectors aligned to corpus order |
| A trained embedding model | `embed(model)` | Document vectors for similarity and downstream models |

`Chord::search()` uses the original text and BM25 ranking. It is useful when exact words matter and returns a document index and score. `Chord::embed()` uses an independently trained model and returns vectors in the same document order; compare those vectors when related meanings may use different words. The two routes can be combined in one application, for example by taking lexical candidates and reranking them with vectors.

## Market surveillance: retrieve relevant desk reports

A desk receives reports from several teams. The program records an external report ID, the text, and the desk label; it tokenizes, segments sentences, and lemmatizes the text once. Labels are attached to the returned Docs before the Chord takes ownership. The report ID remains in the source record, and a search hit's `index` maps back to that record without relying on a score as an identifier.

The three-term query retrieves several reports, not only those containing all three words. BM25 scores matching documents and returns the three strongest results. The printed order is the actual ranking for these inputs. The derivatives filter provides a separate count, while TF-IDF supplies an eight-row feature matrix suitable for a later classifier or clustering step. A larger service would retain a mapper if it needed the same vocabulary for future reports.

```cpp
#include <pluss/nlp.h>

#include <iostream>
#include <string>
#include <vector>

int main() {
  namespace nlp = pluss::ai::nlp;
  struct Report { std::string id, text, desk; };
  const std::vector<Report> reports{
      {"R-101", "Options desks raised margin after volatility climbed.", "derivatives"},
      {"R-102", "A regional bank revised its lending forecast.", "macro"},
      {"R-103", "Futures traders hedged commodity exposure overnight.", "derivatives"},
      {"R-104", "The exchange reported an options margin shortfall.", "derivatives"},
      {"R-105", "A central bank held interest rates steady.", "macro"},
      {"R-106", "The data team refreshed the pricing dashboard.", "operations"},
      {"R-107", "Risk officers reviewed volatility limits for options.", "derivatives"},
      {"R-108", "Hiring increased across the technology sector.", "macro"},
  };

  std::vector<std::string> texts;
  texts.reserve(reports.size());
  for (const auto& report : reports) texts.push_back(report.text);
  nlp::Workflow workflow{.lang = nlp::Language::English,
                         .stages = {nlp::stage::tokenize(), nlp::stage::sentencize(),
                                    nlp::stage::lemmatize()}};
  auto docs = workflow.infer(texts);
  for (std::size_t i = 0; i < docs.size(); ++i) docs[i].doc_label = reports[i].desk;
  const nlp::Chord corpus(std::move(docs));

  std::cout << "reports=" << corpus.size() << '\n';
  std::cout << "derivatives=" << corpus.where_label("derivatives").size() << '\n';
  std::cout << "tfidf_rows=" << corpus.tfidf_sparse().rows << '\n';
  for (const auto& hit : corpus.search("options margin risk", {.top = 3})) {
    const auto i = static_cast<std::size_t>(hit.index);
    std::cout << reports[i].id << " [" << corpus.at(hit.index).doc_label << "]\n";
  }
}
```

Output from the compiled program:

```text
reports=8
derivatives=4
tfidf_rows=8
R-107 [derivatives]
R-101 [derivatives]
R-104 [derivatives]
```

## Incident response: keep a live searchable queue

An incident feed grows after the initial backlog is prepared. This program runs the workflow on the backlog, attaches the severity labels, and appends one newly processed ticket. `append(Doc)` preserves its `sev1` label and adds just that document to the search index. The operator can query the entire queue immediately.

The three returned IDs come from a query about checkout timeouts. Their order reflects term frequencies and document length, and the result index maps back to the ticket ID. This example deliberately processes the incoming ticket before appending it: `process(workflow)` on the whole Chord would replace manually attached labels with fresh workflow output. For a queue where a trained stage produces severity labels itself, whole-corpus processing is appropriate.

```cpp
#include <pluss/nlp.h>

#include <iostream>
#include <string>
#include <vector>

int main() {
  namespace nlp = pluss::ai::nlp;
  struct Ticket { std::string id, text, severity; };
  const std::vector<Ticket> backlog{
      {"INC-41", "Checkout times out when an invoice has many lines.", "sev1"},
      {"INC-42", "Search results load slowly for broad queries.", "sev2"},
      {"INC-43", "The dashboard displays a stale currency symbol.", "sev3"},
      {"INC-44", "Checkout returns a timeout after payment confirmation.", "sev1"},
      {"INC-45", "A report download omits the final row.", "sev2"},
  };

  nlp::Workflow workflow{.lang = nlp::Language::English,
                         .stages = {nlp::stage::tokenize(), nlp::stage::sentencize()}};
  std::vector<std::string> texts;
  for (const auto& ticket : backlog) texts.push_back(ticket.text);
  auto docs = workflow.infer(texts);
  for (std::size_t i = 0; i < docs.size(); ++i) docs[i].doc_label = backlog[i].severity;
  nlp::Chord queue(std::move(docs));

  nlp::Doc incoming = workflow.infer("Checkout timeout repeats for large invoices.");
  incoming.doc_label = "sev1";
  queue.append(std::move(incoming));

  std::cout << "open_tickets=" << queue.size() << '\n';
  std::cout << "sev1_tickets=" << queue.where_label("sev1").size() << '\n';
  std::cout << "new_ticket_tokens=" << queue.at(queue.size() - 1).tokens.size() << '\n';
  std::cout << "checkout_matches=" << queue.search("checkout timeout").size() << '\n';
  for (const auto& hit : queue.search("checkout timeout", {.top = 3})) {
    const auto i = static_cast<std::size_t>(hit.index);
    std::cout << (i < backlog.size() ? backlog[i].id : "INC-46") << '\n';
  }
}
```

Output from the compiled program:

```text
open_tickets=6
sev1_tickets=3
new_ticket_tokens=7
checkout_matches=3
INC-46
INC-44
INC-41
```

## Research discovery: rank abstracts with learned vectors

Lexical search is strong when the query uses the same terms as the documents. A research library may need a second route that compares learned document representations. This program tokenizes and lemmatizes ten abstracts, trains a static embedding model over those Docs, and embeds both the library and a query. The model is explicit and reusable; Chord holds the corpus and delegates vector creation.

The program calculates cosine similarity between the query vector and each document vector, sorts by score, and reports the two nearest paper IDs. The seed makes this small demonstration reproducible. For production retrieval, train on a representative, much larger corpus and evaluate ranking quality against held-out relevance judgments. Chord's vector output preserves document order, which is what makes the paper-ID lookup reliable.

```cpp
#include <pluss/nlp.h>

#include <algorithm>
#include <iostream>
#include <string>
#include <utility>
#include <vector>

int main() {
  namespace nlp = pluss::ai::nlp;
  struct Paper { std::string id, abstract; };
  const std::vector<Paper> papers{
      {"BIO-1", "Protein folding predicts three dimensional structure from amino acid sequences."},
      {"BIO-2", "Amino acid contacts improve protein structure prediction and folding models."},
      {"BIO-3", "Cellular proteins adopt stable structures through folding pathways."},
      {"BIO-4", "Sequence alignment identifies conserved amino acid patterns in proteins."},
      {"BIO-5", "Molecular simulations estimate protein contacts and structural stability."},
      {"BIO-6", "Structural biology measures folding changes in protein complexes."},
      {"AST-1", "Galaxy surveys measure stellar populations and redshift distributions."},
      {"AST-2", "Stellar spectra reveal the chemical evolution of distant galaxies."},
      {"AST-3", "A telescope survey maps galactic structure across the night sky."},
      {"AST-4", "Redshift measurements locate galaxies in a large stellar survey."},
  };

  nlp::Workflow workflow{.lang = nlp::Language::English,
                         .stages = {nlp::stage::tokenize(), nlp::stage::lemmatize()}};
  std::vector<std::string> texts;
  for (const auto& paper : papers) texts.push_back(paper.abstract);
  const nlp::Chord library = nlp::Chord::from_texts(texts, workflow);

  nlp::embed::Embedder model({.width = 24, .window = 3, .negative_samples = 2,
                              .epochs = 12, .batch_size = 32, .seed = 17});
  const auto trained = model.learn(library.docs());
  if (!trained.ok()) { std::cerr << trained.message << '\n'; return 1; }
  const auto paper_vectors = library.embed(model);
  const auto query_doc = workflow.infer("amino acid protein folding structure");
  auto query_vector = model.embed(query_doc);
  if (!query_vector.ok()) { std::cerr << query_vector.status().message << '\n'; return 1; }

  std::vector<std::pair<std::size_t, double>> ranked;
  for (std::size_t i = 0; i < paper_vectors.size(); ++i)
    ranked.emplace_back(i, nlp::embed::Embedder::similarity(query_vector.value(), paper_vectors[i]));
  std::sort(ranked.begin(), ranked.end(), [](const auto& a, const auto& b) {
    return a.second == b.second ? a.first < b.first : a.second > b.second;
  });

  std::cout << "indexed_abstracts=" << library.size() << '\n';
  std::cout << "vector_width=" << paper_vectors.front().size() << '\n';
  std::cout << "top_papers=" << papers[ranked[0].first].id << ","
            << papers[ranked[1].first].id << '\n';
}
```

Output from the compiled program:

```text
indexed_abstracts=10
vector_width=24
top_papers=BIO-1,BIO-2
```

## Compliance screening: combine labels, entities, and features

A screening pipeline often has different signals: a document-level review decision, recognized organizations, and lexical terms that warrant investigation. This program starts from six notices, tokenizes them, attaches review labels, and supplies organization spans. The span assignments stand in for annotations from a trained entity-recognition stage or an upstream review system; the example does not claim that tokenization alone recognizes organizations.

Filtering by `ORG` finds notices mentioning an annotated organization. Filtering by `review` produces a separate queue and a TF-IDF matrix whose rows correspond only to that queue. The search query ranks the original six notices, and each hit index resolves to its external notice ID. This layout keeps human review labels, model annotations, and retrieval results in the same document collection without flattening away their provenance.

```cpp
#include <pluss/nlp.h>

#include <iostream>
#include <string>
#include <vector>

int main() {
  namespace nlp = pluss::ai::nlp;
  struct Notice { std::string id, text; bool review; };
  const std::vector<Notice> notices{
      {"N-01", "Northstar reported an unusual payment to a supplier.", true},
      {"N-02", "Orion updated its annual procurement policy.", false},
      {"N-03", "The committee approved routine travel expenses.", false},
      {"N-04", "Northstar disclosed a delayed sanctions screening review.", true},
      {"N-05", "Orion flagged a supplier invoice for audit.", true},
      {"N-06", "The archive was refreshed after a software update.", false},
  };

  nlp::Workflow workflow{.lang = nlp::Language::English,
                         .stages = {nlp::stage::tokenize(), nlp::stage::sentencize()}};
  std::vector<std::string> texts;
  for (const auto& notice : notices) texts.push_back(notice.text);
  auto docs = workflow.infer(texts);
  for (std::size_t i = 0; i < docs.size(); ++i) {
    docs[i].doc_label = notices[i].review ? "review" : "routine";
    if (i != 2 && i != 5) docs[i].entities.push_back({0, 1, "ORG"});
  }
  const nlp::Chord corpus(std::move(docs));
  const auto organizations = corpus.where_entity("ORG");
  const auto review = corpus.where_label("review");

  std::cout << "notices=" << corpus.size() << '\n';
  std::cout << "organization_notices=" << organizations.size() << '\n';
  std::cout << "review_queue=" << review.size() << '\n';
  std::cout << "review_tfidf_rows=" << review.tfidf_sparse().rows << '\n';
  for (const auto& hit : corpus.search("supplier audit screening", {.top = 3}))
    std::cout << notices[static_cast<std::size_t>(hit.index)].id << '\n';
}
```

Output from the compiled program:

```text
notices=6
organization_notices=4
review_queue=3
review_tfidf_rows=3
N-05
N-04
N-01
```

## Operational contracts

- A Chord owns Docs in insertion order. `at(index)` and `docs()` return read-only references so indexed text stays synchronized with search. External IDs belong in the surrounding application record; retain the same order when mapping hits back to those IDs.
- `append(text)` gives immediate lexical search but no token, sentence, or entity annotations. Run a workflow first and append a Doc when those layers are needed. `process(workflow)` replaces annotations for the whole collection and rebuilds the index once.
- Search uses CodeN word splitting and ASCII case folding. Its BM25 options provide an explicit result limit and ranking controls. Assess the analyzer and ranking against the language and data in the application before relying on it for multilingual retrieval.
- `where_label` and `where_entity` read annotations that are already present; they do not train classifiers or recognizers. Filtering returns a new Chord and preserves selected Docs in corpus order.
- `tfidf_sparse()` learns a mapper on the current corpus each call. Retain a separate `vectorize::Mapper` when future records must use the same feature vocabulary. An embedding model likewise has its own training and persistence lifecycle.
- Invalid Chord indexes, search controls, and delegated model failures surface as `pluss::Error`. Handle these at an application boundary where a user can see a useful diagnostic.

For every method signature, errors, and three smaller examples, see the [`Chord` API reference](api/nlp/corpus/Chord.md). Its method pages sit directly under the class page in the reference navigation.
