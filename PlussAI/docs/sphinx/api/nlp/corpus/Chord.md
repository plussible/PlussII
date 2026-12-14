# Chord: a searchable document corpus

`pluss::ai::nlp::Chord` holds a collection of [`Doc`](../core/Doc.md) objects and
coordinates corpus work. It keeps every document's tokens, sentences, entities,
labels, and other annotations intact. It also maintains an inverted index of
the original text for fast lexical search. A `Chord` can use the existing
[`Workflow`](../workflow/Workflow.md), [`Mapper`](../vectorize/Mapper.md), and
[`Embedder`](../embed/Embedder.md); those engines remain independently usable.

Include `<pluss/nlp.h>`. `pluss::ai::nlp` is the public namespace alias.

## Practical examples

### Example 1: Build and inspect a corpus

`Chord(std::vector<Doc>)` accepts documents already prepared by a workflow.
`Chord::from_texts(texts, workflow)` runs that workflow over all input texts
and constructs the collection. `append(Doc)` preserves annotations, while
`append(text)` stores raw text for processing later. `process(workflow)` runs
the workflow over all stored text, replacing the annotations as it does.

This example tokenizes three documents, keeps their labels, builds a sparse
TF-IDF matrix, and retrieves the document containing *hedge*.

```cpp
#include <pluss/nlp.h>

#include <iostream>
#include <vector>

int main() {
  namespace nlp = pluss::ai::nlp;

  nlp::Workflow workflow{
      .lang = nlp::Language::English,
      .stages = {nlp::stage::tokenize(), nlp::stage::sentencize()},
  };
  auto docs = workflow.infer(std::vector<std::string>{
      "Risk models price options.",
      "Neural models classify text.",
      "Options hedge market risk.",
  });
  docs[0].doc_label = "finance";
  docs[2].doc_label = "finance";
  nlp::Chord chord(std::move(docs));

  std::cout << "documents: " << chord.size() << '\n';
  std::cout << "finance documents: " << chord.where_label("finance").size() << '\n';
  std::cout << "TF-IDF rows: " << chord.tfidf_sparse().rows << '\n';
  for (const auto& hit : chord.search("hedge")) {
    std::cout << "match " << hit.index << ": " << chord.at(hit.index).text << '\n';
  }
}
```

Output from the compiled example:

```text
documents: 3
finance documents: 2
TF-IDF rows: 3
match 2: Options hedge market risk.
```

### Example 2: Append documents and tune ranking

Start with raw text, then add a third document without rebuilding the earlier postings. The repeated occurrence of *risk* makes the new document the highest-ranked result. Processing the whole collection adds token and sentence annotations while leaving the lexical search results available. The `top` and `b` options limit results and tune length normalization.

```cpp
#include <pluss/nlp.h>

#include <iostream>

int main() {
  namespace nlp = pluss::ai::nlp;

  nlp::Chord chord;
  chord.append("Markets price risk daily.");
  chord.append("Models classify text.");
  std::cout << "initial risk matches: " << chord.search("risk").size() << '\n';

  chord.append("Risk risk and hedging drive options.");
  const auto hits = chord.search("risk", {.top = 2, .b = 0.5});
  std::cout << "top match: " << hits.front().index << '\n';
  std::cout << "matches returned: " << hits.size() << '\n';

  nlp::Workflow workflow{.lang = nlp::Language::English,
                         .stages = {nlp::stage::tokenize(), nlp::stage::sentencize()}};
  chord.process(workflow);
  std::cout << "processed tokens: " << chord.at(2).tokens.size() << '\n';
  std::cout << "risk matches after processing: " << chord.search("risk").size() << '\n';
}
```

Output from the compiled example:

```text
initial risk matches: 1
top match: 2
matches returned: 2
processed tokens: 7
risk matches after processing: 2
```

### Example 3: Filter entities and embed a corpus

A corpus can mix annotated document selection with trainable representations. Here two documents contain an entity labeled `FINANCE`. The embedding model learns from the full tokenized corpus, then `Chord::embed()` returns one eight-dimensional vector per document. The exact vector coordinates depend on training; the printed shape is the stable contract this example checks.

```cpp
#include <pluss/nlp.h>

#include <iostream>
#include <vector>

int main() {
  namespace nlp = pluss::ai::nlp;

  nlp::Workflow workflow{.lang = nlp::Language::English,
                         .stages = {nlp::stage::tokenize(), nlp::stage::sentencize()}};
  auto docs = workflow.infer(std::vector<std::string>{
      "Options hedge risk in markets.",
      "Stocks and options trade in markets.",
      "Language models process text.",
  });
  docs[0].entities.push_back({0, 1, "FINANCE"});
  docs[1].entities.push_back({0, 1, "FINANCE"});
  nlp::Chord chord(std::move(docs));
  const auto finance = chord.where_entity("FINANCE");

  nlp::embed::Embedder model({.width = 8, .window = 2, .negative_samples = 2,
                              .epochs = 2, .batch_size = 16, .seed = 7});
  const auto trained = model.learn(chord.docs());
  if (!trained.ok()) {
    std::cerr << trained.message << '\n';
    return 1;
  }
  const auto vectors = chord.embed(model);

  std::cout << "finance documents: " << finance.size() << '\n';
  std::cout << "document vectors: " << vectors.size() << '\n';
  std::cout << "vector width: " << vectors.front().size() << '\n';
}
```

Output from the compiled example:

```text
finance documents: 2
document vectors: 3
vector width: 8
```

### Example 4: Preserve labels and report invalid calls

Single-label and multi-label predictions are both recognized by `where_label()`. Entity filtering reads the existing entity spans. Both filters return independent Chords with the selected documents and annotations. The final calls demonstrate that invalid indexes and ranking parameters raise `pluss::Error`.

```cpp
#include <pluss/nlp.h>

#include <iostream>
#include <vector>

int main() {
  namespace nlp = pluss::ai::nlp;

  nlp::Workflow workflow{.lang = nlp::Language::English,
                         .stages = {nlp::stage::tokenize()}};
  auto docs = workflow.infer(std::vector<std::string>{
      "Markets moved today.", "A bank announced earnings.",
      "A botanist studied orchids.",
  });
  docs[0].doc_label = "finance";
  docs[1].doc_labels = {{"finance", 0.92}, {"business", 0.73}};
  docs[1].entities = {{1, 2, "ORG"}};
  docs[2].doc_label = "science";

  nlp::Chord chord(std::move(docs));
  std::cout << "finance: " << chord.where_label("finance").size() << '\n';
  std::cout << "organizations: " << chord.where_entity("ORG").size() << '\n';
  std::cout << "science: " << chord.where_label("science").at(0).text << '\n';

  try {
    (void)chord.at(9);
  } catch (const pluss::Error&) {
    std::cout << "out-of-range access raised pluss::Error\n";
  }
  try {
    (void)chord.search("bank", {.k1 = 0.0});
  } catch (const pluss::Error&) {
    std::cout << "invalid search options raised pluss::Error\n";
  }
}
```

Output from the compiled example:

```text
finance: 2
organizations: 1
science: A botanist studied orchids.
out-of-range access raised pluss::Error
invalid search options raised pluss::Error
```

## Search and ranking

`search(query)` returns `Hit` records containing a zero-based document index
and a BM25 relevance score. Documents without a matching query term are
omitted. More frequent matching terms raise a score; a term found in few
documents contributes more than a term found in most. Length normalization
keeps long documents from gaining an automatic advantage. Ties retain corpus
order. `at(hit.index)` retrieves the matched `Doc`.

`SearchOptions` provides four explicit controls:

| Option | Default | Effect |
| --- | ---: | --- |
| `top` | `10` | Maximum results; zero returns none |
| `k1` | `1.2` | Term-frequency saturation; must be positive |
| `b` | `0.75` | Document-length normalization, from `0` to `1` |
| `min_score` | `0` | Only scores greater than this threshold are returned |

For example, `chord.search("risk options", {.top = 5, .b = 0.5})`
requests at most five matches. Repeated query words count once. Search
normalizes indexed text and queries with the same CodeN word splitting and
ASCII case folding used by the current lexical vectorizer. It searches the
original text, so changes to a `Doc`'s labels or lemmas do not silently alter
its search terms. `append()` indexes only the new document; constructing a
Chord or calling `process()` builds the index once for the full collection.

## Filters, features, and embeddings

`where_label(label)` selects documents whose single `doc_label` or multilabel
`doc_labels` contain the requested label. `where_entity(label)` selects
documents with at least one entity span bearing that label. Both return new
`Chord` objects that retain the selected documents and their annotations.

`describe()` delegates to `vectorize::describe()` and returns
`CorpusStats`, including document, token, sentence, and vocabulary counts.
`tfidf_sparse()` learns a mapper on this corpus and returns its sparse TF-IDF
matrix. It accepts the same map, document, and TF-IDF options as the mapper.
`embed(model)` asks an already trained `embed::Embedder` for one vector per
document. Train that model using its `learn(chord.docs())` method first.

`docs()` returns a read-only reference to the stored document vector.
`at(index)` returns a read-only reference to one document. Read-only access
keeps the search index in sync with stored text. Add documents with `append()`;
`clear()` empties both the documents and the index.

Invalid indexes and search options raise `pluss::Error`. `tfidf_sparse()` and
`embed()` also raise `pluss::Error` when their delegated engine reports a
failure, including an embedding model used before training.

## Methods

| Method | Result | Purpose |
| --- | --- | --- |
| `from_texts(texts, workflow)` | `Chord` | Process an input batch and retain its documents |
| `size()`, `empty()`, `at(index)`, `docs()` | Counts or read-only views | Inspect the stored collection |
| `append(doc)`, `append(text)`, `process(workflow)`, `clear()` | Updated collection | Grow, annotate, or reset the collection |
| `search(query, options)` | `std::vector<Hit>` | Rank lexical matches with BM25 |
| `where_label(label)`, `where_entity(label)` | `Chord` | Select annotated documents |
| `describe(options)` | `CorpusStats` | Summarize document and term counts |
| `tfidf_sparse(map, doc, tfidf)` | Sparse matrix | Learn and apply a TF-IDF mapper |
| `embed(model)` | Document vectors | Use an already trained embedding model |

## Changelog

- Introduced `Chord` as a document collection with incremental lexical indexing, BM25 search, annotation filters, corpus statistics, and vectorization and embedding bridges.
