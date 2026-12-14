<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: b8509452b6f5 -->
<!-- pluss-hand-authored -->

# `pluss::ai::nlp::Chord::tfidf_sparse`

[Back to `Chord`](../Chord.md)

## Signature

```cpp
pluss::ai::classic::SparseTripletMatrix tfidf_sparse(pluss::ai::classic::LexiconMapOptions map_options = {}, vectorize::DocMapOptions doc_options = {}, const pluss::ai::classic::TfIdfMapOptions& tfidf_options = {}) const;
```

## What It Does

Learns a vocabulary on the Chord documents and maps those same documents to a sparse TF-IDF matrix. Each row corresponds to a corpus position; columns follow the mapper vocabulary. The mapper is local to this call, so calling again relearns the current corpus rather than reusing an old vocabulary. For repeated training and inference with an identical feature space, retain a separate `vectorize::Mapper` instead.

## Parameters

`map_options` controls feature selection and n-grams. `doc_options` controls lemma and punctuation use. `tfidf_options` controls weighting and normalization.

## Returns

A sparse triplet matrix with one row per Doc.

## Errors

Mapper learning or mapping failure is translated to `pluss::Error`, including a vocabulary filter that removes every term.

## Practical Notes

The returned matrix is useful for an immediate analysis of this Chord. Because the mapper is trained inside the call and then discarded, its column vocabulary is not an artifact for later inference. Keep an explicit `vectorize::Mapper` when train and test data must share columns.

## Practical Examples

### Example 1

Map a two-document corpus.

```cpp
#include <pluss/nlp.h>
#include <iostream>
#include <string>
#include <utility>
#include <vector>

int main() {
  namespace nlp = pluss::ai::nlp;

  nlp::Chord corpus; corpus.append("red blue").append("red green");
  const auto matrix = corpus.tfidf_sparse();
  std::cout << matrix.rows << " " << matrix.cols << "\n";
}
```

Output

```text
2 3
```

### Example 2

Select a vocabulary that occurs in both documents.

```cpp
#include <pluss/nlp.h>
#include <iostream>
#include <string>
#include <utility>
#include <vector>

int main() {
  namespace nlp = pluss::ai::nlp;

  nlp::Chord corpus; corpus.append("red blue").append("red green");
  const auto matrix = corpus.tfidf_sparse({.min_document_frequency = 2});
  std::cout << matrix.rows << " " << matrix.cols << "\n";
}
```

Output

```text
2 1
```

### Example 3

Reject a document-frequency requirement no term can satisfy.

```cpp
#include <pluss/nlp.h>
#include <iostream>
#include <string>
#include <utility>
#include <vector>

int main() {
  namespace nlp = pluss::ai::nlp;

  nlp::Chord corpus; corpus.append("red blue").append("red green");
  try { (void)corpus.tfidf_sparse({.min_document_frequency = 3}); }
  catch (const pluss::Error&) { std::cout << "no surviving vocabulary\n"; }
}
```

Output

```text
no surviving vocabulary
```

## See Also

- [`Chord`](../Chord.md) -- the collection and its method index.
- [`embed`](embed.md) -- a related corpus operation.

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
