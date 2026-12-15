<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 26e510b9a0f4 -->

# `pluss::ai::nlp::Chord::describe`

[Back to `pluss::ai::nlp::Chord`](../Chord.md)

Counts over the whole collection.

## Signature

```cpp
pluss::ai::nlp::vectorize::CorpusStats pluss::ai::nlp::Chord::describe(
    pluss::ai::nlp::vectorize::DocMapOptions options = {}) const;
```

## What It Does

Counts documents, sentences and terms and builds the vocabulary from the documents' annotations. A document without tokens, such as text appended without a workflow, is counted from its raw text, with no lemmas and no sentences.

## Parameters

`pluss::ai::nlp::vectorize::DocMapOptions options`
: Which form of a token is a term: `use_lemmas` and `skip_punct`. See [`DocMapOptions`](../../vectorize/DocMapOptions.md).

## Returns

A [`CorpusStats`](../../vectorize/CorpusStats.md).

## Errors

It raises no errors of its own.

## Practical Examples

### Example 1

The main counts.

<!-- example: NodeB/reference/corpus/describe_1.cpp -->
```cpp
#include <pluss/nlp.h>

#include <iostream>

namespace nlp = pluss::ai::nlp;

int main() {
  const nlp::Workflow lemmas{.stages = {nlp::stage::tokenize(), nlp::stage::sentencize(), nlp::stage::lemmatize()}};
  const auto chord = nlp::Chord::from_texts({"Cats ran. The cat runs!", "The dog runs."}, lemmas);

  const auto stats = chord.describe();

  std::cout << "documents " << stats.doc_count << "\n";
  std::cout << "sentences " << stats.sentence_count << "\n";
  std::cout << "terms " << stats.token_count << ", distinct " << stats.unique_term_count << "\n";
}
```

Output

```text
documents 2
sentences 3
terms 8, distinct 5
```
<!-- /example -->

### Example 2

Both options turned off.

<!-- example: NodeB/reference/corpus/describe_2.cpp -->
```cpp
#include <pluss/nlp.h>

#include <iostream>

namespace nlp = pluss::ai::nlp;

int main() {
  const nlp::Workflow lemmas{.stages = {nlp::stage::tokenize(), nlp::stage::sentencize(), nlp::stage::lemmatize()}};
  const auto chord = nlp::Chord::from_texts({"Cats ran. The cat runs!", "The dog runs."}, lemmas);
  const auto show = [](const nlp::vectorize::CorpusStats& s) {
    std::cout << s.doc_count << " documents, " << s.token_count << " terms, " << s.unique_term_count << " distinct\n";
  };

  show(chord.describe());
  show(chord.describe({.use_lemmas = false}));
  show(chord.describe({.skip_punct = false}));
}
```

Output

```text
2 documents, 8 terms, 5 distinct
2 documents, 8 terms, 6 distinct
2 documents, 11 terms, 7 distinct
```
<!-- /example -->

### Example 3

The vocabulary and per-document counts.

<!-- example: NodeB/reference/corpus/describe_3.cpp -->
```cpp
#include <pluss/nlp.h>
#include <pluss/tils.h>

#include <iostream>
#include <string>
#include <vector>

namespace nlp = pluss::ai::nlp;

template <class T>
std::string join(const std::vector<T>& values) { return pluss::tils::OutputEngine::join(values, " "); }

// The values of a Series as doubles.
std::vector<double> reals(const pluss::Series& x) { return x.to(pluss::ScalarType::Float64).items<double>(); }

int main() {
  const nlp::Workflow lemmas{.stages = {nlp::stage::tokenize(), nlp::stage::sentencize(), nlp::stage::lemmatize()}};
  const auto chord = nlp::Chord::from_texts({"Cats ran. The cat runs!", "The dog runs."}, lemmas);

  // The vocabulary with the number of documents holding each term, and each document's counts.
  const auto stats = chord.describe();
  const auto frequency = reals(stats.document_frequency);
  for (std::int64_t i = 0; i < stats.unique_term_count; ++i) {
    std::cout << stats.vocabulary.at(i) << " " << frequency[i] << "\n";
  }
  std::cout << "terms per document: " << join(reals(stats.document_token_counts)) << "\n";
  std::cout << "distinct per document: " << join(reals(stats.document_unique_term_counts)) << "\n";
}
```

Output

```text
run 2
the 2
cat 1
dog 1
ran 1
terms per document: 5 3
distinct per document: 4 3
```
<!-- /example -->

### Example 4

Unprocessed text.

<!-- example: NodeB/reference/corpus/describe_4.cpp -->
```cpp
#include <pluss/nlp.h>

#include <iostream>

namespace nlp = pluss::ai::nlp;

int main() {
  // Without a workflow the words come from the raw text, and no sentences are known.
  nlp::Chord chord;
  chord.append("Cats ran. The cat runs!");

  const auto stats = chord.describe();
  std::cout << stats.token_count << " terms, " << stats.sentence_count << " sentences\n";
}
```

Output

```text
5 terms, 0 sentences
```
<!-- /example -->

## See Also

- [`tfidf_sparse`](tfidf_sparse.md)

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="clear.html">
    <span class="label">Previous</span>
    <span class="title">clear</span>
  </a>
  <a class="next-link" href="docs.html">
    <span class="label">Next</span>
    <span class="title">docs</span>
  </a>
</div>
<!-- apiref:nav:end -->
