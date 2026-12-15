<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 46992e1f1fa8 -->

# `pluss::ai::nlp::Chord::tfidf_sparse`

[Back to `pluss::ai::nlp::Chord`](../Chord.md)

A TF-IDF matrix of the collection.

## Signature

```cpp
pluss::ai::classic::SparseTripletMatrix pluss::ai::nlp::Chord::tfidf_sparse(
    pluss::ai::classic::LexiconMapOptions map_options = {},
    pluss::ai::nlp::vectorize::DocMapOptions doc_options = {},
    const pluss::ai::classic::TfIdfMapOptions& tfidf_options = {}) const;
```

## What It Does

Learns a vocabulary from these documents and weighs each term of each document by how often it occurs there and how rare it is in the collection. Each call learns the vocabulary again. When later documents must use the same columns, keep a [`Mapper`](../../vectorize/Mapper.md) instead. A document without tokens is taken from its raw text, with no lemmas.

## Parameters

`pluss::ai::classic::LexiconMapOptions map_options`
: How the vocabulary is learned. See [`LexiconMapOptions`](../../../classic/text/LexiconMapOptions.md).

`pluss::ai::nlp::vectorize::DocMapOptions doc_options`
: Which form of a token is a term. See [`DocMapOptions`](../../vectorize/DocMapOptions.md).

`const pluss::ai::classic::TfIdfMapOptions& tfidf_options`
: The weighting. See [`TfIdfMapOptions`](../../../classic/text/TfIdfMapOptions.md).

## Returns

A [`SparseTripletMatrix`](../../../classic/sparse/SparseTripletMatrix.md) with one row per document, in order. To name it or the two options types in your own code, include `<pluss/ml.h>` as well.

## Errors

A `pluss::Error` when no vocabulary can be learned, for example from an empty Chord.

## Practical Examples

### Example 1

The matrix of two documents.

<!-- example: NodeB/reference/corpus/tfidf_sparse_1.cpp -->
```cpp
#include <pluss/ml.h>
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
  const auto size = [](const pluss::ai::classic::SparseTripletMatrix& m) {
    std::cout << m.rows << " x " << m.cols << ", " << m.values.size(0) << " entries\n";
  };

  const auto matrix = chord.tfidf_sparse();

  size(matrix);
  std::cout << "rows    " << join(matrix.row_indices.items<std::int64_t>()) << "\n";
  std::cout << "columns " << join(matrix.column_indices.items<std::int64_t>()) << "\n";
  std::cout << "weights " << join(reals(matrix.values)) << "\n";
}
```

Output

```text
2 x 5, 7 entries
rows    0 0 0 0 1 1 1
columns 0 1 2 4 0 1 3
weights 0.29017020899133733 0.29017020899133733 0.8156482082995572 0.4078241041497786 0.5015489070943787 0.5015489070943787 0.7049094889309326
```
<!-- /example -->

### Example 2

Vocabulary options.

<!-- example: NodeB/reference/corpus/tfidf_sparse_2.cpp -->
```cpp
#include <pluss/ml.h>
#include <pluss/nlp.h>

#include <iostream>

namespace nlp = pluss::ai::nlp;

int main() {
  const nlp::Workflow lemmas{.stages = {nlp::stage::tokenize(), nlp::stage::sentencize(), nlp::stage::lemmatize()}};
  const auto chord = nlp::Chord::from_texts({"Cats ran. The cat runs!", "The dog runs."}, lemmas);
  const auto size = [](const pluss::ai::classic::SparseTripletMatrix& m) {
    std::cout << m.rows << " x " << m.cols << ", " << m.values.size(0) << " entries\n";
  };

  // How the vocabulary is learned.
  size(chord.tfidf_sparse());
  size(chord.tfidf_sparse({.max_features = 3}));
  size(chord.tfidf_sparse({.min_document_frequency = 2}));
  size(chord.tfidf_sparse({.min_ngram = 1, .max_ngram = 2}));
  size(chord.tfidf_sparse({.min_ngram = 2, .max_ngram = 2}));
  size(chord.tfidf_sparse({.keep_punct = true}, {.skip_punct = false}));
}
```

Output

```text
2 x 5, 7 entries
2 x 3, 5 entries
2 x 2, 4 entries
2 x 11, 13 entries
2 x 6, 6 entries
2 x 7, 10 entries
```
<!-- /example -->

### Example 3

Term options.

<!-- example: NodeB/reference/corpus/tfidf_sparse_3.cpp -->
```cpp
#include <pluss/ml.h>
#include <pluss/nlp.h>

#include <iostream>

namespace nlp = pluss::ai::nlp;

int main() {
  const nlp::Workflow lemmas{.stages = {nlp::stage::tokenize(), nlp::stage::sentencize(), nlp::stage::lemmatize()}};
  const auto chord = nlp::Chord::from_texts({"Cats ran. The cat runs!", "The dog runs."}, lemmas);
  const auto size = [](const pluss::ai::classic::SparseTripletMatrix& m) {
    std::cout << m.rows << " x " << m.cols << ", " << m.values.size(0) << " entries\n";
  };

  // Which form of a word is a term, and whether case is folded.
  size(chord.tfidf_sparse({}, {.use_lemmas = true}));
  size(chord.tfidf_sparse({}, {.use_lemmas = false}));
  size(chord.tfidf_sparse({.lowercase = false}, {.use_lemmas = false}));
}
```

Output

```text
2 x 5, 7 entries
2 x 6, 8 entries
2 x 6, 8 entries
```
<!-- /example -->

### Example 4

Weighting options. The values are the first document's weights for desk and risk, then the second document's weight for desk.

<!-- example: NodeB/reference/corpus/tfidf_sparse_4.cpp -->
```cpp
#include <pluss/ml.h>
#include <pluss/nlp.h>
#include <pluss/tils.h>

#include <iostream>
#include <string>
#include <vector>

namespace nlp = pluss::ai::nlp;

// Splits text into words and sentences.
nlp::Workflow tokenizer() {
  return {.stages = {nlp::stage::tokenize(), nlp::stage::sentencize()}};
}

template <class T>
std::string join(const std::vector<T>& values) { return pluss::tils::OutputEngine::join(values, " "); }

// The values of a Series as doubles.
std::vector<double> reals(const pluss::Series& x) { return x.to(pluss::ScalarType::Float64).items<double>(); }

int main() {
  const auto chord = nlp::Chord::from_texts({"risk risk risk desk", "desk"}, tokenizer());
  const auto weights = [&](const pluss::ai::classic::LexiconMapOptions& map,
                           const pluss::ai::classic::TfIdfMapOptions& tfidf) {
    std::cout << "  " << join(reals(chord.tfidf_sparse(map, {}, tfidf).values)) << "\n";
  };
  std::cout << "default\n";
  weights({}, {});
  std::cout << "not normalised\n";
  weights({}, {.l2_normalize = false});
  std::cout << "not smoothed\n";
  weights({}, {.smooth_idf = false, .l2_normalize = false});
  std::cout << "sublinear\n";
  weights({}, {.sublinear_tf = true, .l2_normalize = false});
  std::cout << "binary\n";
  weights({.binary = true}, {.l2_normalize = false});
}
```

Output

```text
default
  0.23076792961123066 0.9730088194168366 1
not normalised
  1 4.216395324324493 1
not smoothed
  1 5.079441541678336 1
sublinear
  1 2.9495263471700475 1
binary
  1 1.4054651081081644 1
```
<!-- /example -->

### Example 5

The error.

<!-- example: NodeB/reference/corpus/tfidf_sparse_5.cpp -->
```cpp
#include <pluss/nlp.h>

#include <iostream>

namespace nlp = pluss::ai::nlp;

int main() {
  const nlp::Chord nothing;
  try {
    (void)nothing.tfidf_sparse();
  } catch (const pluss::Error& e) {
    std::cout << e.message() << "\n";
  }
}
```

Output

```text
Chord::tfidf_sparse: LexiconMapper::learn requires at least one document.
```
<!-- /example -->

## See Also

- [`describe`](describe.md)
- [`Mapper`](../../vectorize/Mapper.md)

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="size.html">
    <span class="label">Previous</span>
    <span class="title">size</span>
  </a>
  <a class="next-link" href="where_entity.html">
    <span class="label">Next</span>
    <span class="title">where_entity</span>
  </a>
</div>
<!-- apiref:nav:end -->
