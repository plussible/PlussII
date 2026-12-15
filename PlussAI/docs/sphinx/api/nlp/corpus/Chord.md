# `pluss::ai::nlp::Chord`

A collection of documents that can be searched, filtered, counted and turned into features.

## Signature

```cpp
pluss::ai::nlp::Chord::Chord() = default;
explicit pluss::ai::nlp::Chord::Chord(std::vector<pluss::ai::nlp::Doc> docs);
```

## Construction

Start empty and [`append`](Chord/append.md), pass documents you already hold to the constructor, or build from raw strings
with [`from_texts`](Chord/from_texts.md). Include `<pluss/nlp.h>`.

## State

A Chord owns its documents in insertion order, each with all its annotations, and a search index over their original
text. The documents can be read but not edited in place, so the index always matches them. A Chord is a value: copying it
copies both.

## Methods

| Method | What it gives |
| --- | --- |
| [`from_texts`](Chord/from_texts.md) | Builds a Chord by running a workflow over a list of texts. |
| [`size`](Chord/size.md) | The number of documents. |
| [`empty`](Chord/empty.md) | Whether there are no documents. |
| [`at`](Chord/at.md) | One document by position. |
| [`docs`](Chord/docs.md) | All the documents, in order. |
| [`append`](Chord/append.md) | Adds one document at the end. |
| [`process`](Chord/process.md) | Runs a workflow over every stored text. |
| [`clear`](Chord/clear.md) | Removes every document. |
| [`search`](Chord/search.md) | Ranks documents against a query. |
| [`where_label`](Chord/where_label.md) | The documents with a given label. |
| [`where_entity`](Chord/where_entity.md) | The documents that mention a kind of entity. |
| [`describe`](Chord/describe.md) | Counts over the whole collection. |
| [`tfidf_sparse`](Chord/tfidf_sparse.md) | A TF-IDF matrix of the collection. |
| [`embed`](Chord/embed.md) | One vector for each document. |

Its option and result types are [`SearchOptions`](SearchOptions.md) and [`Hit`](Hit.md).

## Changelog

- **0.0.7** -- first documented.

## Practical Examples

### Example 1

An empty Chord filled by hand.

<!-- example: NodeB/reference/corpus/Chord_1.cpp -->
```cpp
#include <pluss/nlp.h>

#include <iostream>

namespace nlp = pluss::ai::nlp;

int main() {
  nlp::Chord chord;
  chord.append("Options hedge market risk.").append("Orchids need shade.");

  std::cout << chord.size() << " documents\n";
  for (const auto& hit : chord.search("hedge")) std::cout << chord.at(hit.index).text << "\n";
}
```

Output

```text
2 documents
Options hedge market risk.
```
<!-- /example -->

### Example 2

From prepared documents.

<!-- example: NodeB/reference/corpus/Chord_2.cpp -->
```cpp
#include <pluss/nlp.h>

#include <iostream>
#include <string>
#include <utility>
#include <vector>

namespace nlp = pluss::ai::nlp;

// Splits text into words and sentences.
nlp::Workflow tokenizer() {
  return {.stages = {nlp::stage::tokenize(), nlp::stage::sentencize()}};
}

int main() {
  // From documents a workflow has prepared, with labels of your own.
  auto docs = tokenizer().infer(std::vector<std::string>{"Banks raised rates.", "Orchids bloomed."});
  docs[0].doc_label = "finance";
  docs[1].doc_label = "nature";
  const nlp::Chord chord(std::move(docs));

  std::cout << chord.where_label("finance").at(0).text << "\n";
  std::cout << chord.describe().token_count << " terms\n";
}
```

Output

```text
Banks raised rates.
5 terms
```
<!-- /example -->

### Example 3

Copying.

<!-- example: NodeB/reference/corpus/Chord_3.cpp -->
```cpp
#include <pluss/nlp.h>

#include <iostream>

namespace nlp = pluss::ai::nlp;

int main() {
  // A Chord is a value: a copy can grow on its own.
  nlp::Chord first;
  first.append("alpha");
  nlp::Chord second = first;
  second.append("beta");

  std::cout << first.size() << " " << second.size() << "\n";
}
```

Output

```text
1 2
```
<!-- /example -->

## See Also

- [`Doc`](../core/Doc.md)
- [`Workflow`](../workflow/Workflow.md)

<!-- apiref:toctree:start -->
```{toctree}
:maxdepth: 1
:hidden:

Chord/Introduction
Chord/append
Chord/at
Chord/clear
Chord/describe
Chord/docs
Chord/embed
Chord/empty
Chord/from_texts
Chord/process
Chord/search
Chord/size
Chord/tfidf_sparse
Chord/where_entity
Chord/where_label
```
<!-- apiref:toctree:end -->
