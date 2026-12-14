<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 984aeeae6aa2 -->
<!-- pluss-hand-authored -->

# `pluss::ai::nlp::Chord::describe`

[Back to `Chord`](../Chord.md)

## Signature

```cpp
vectorize::CorpusStats describe(vectorize::DocMapOptions options = {}) const;
```

## What It Does

Delegates corpus analysis to the existing vectorizer. The report includes document, token, sentence, and phrase counts, document-level count Series, a vocabulary Note, and document frequencies. The DocMapOptions decide whether available lemmas or surface forms define terms and whether punctuation contributes. `describe()` reads Docs without changing them or the search index.

## Parameters

`options.use_lemmas` uses existing token lemmas when present; `options.skip_punct` excludes punctuation from the term analysis.

## Returns

A `CorpusStats` value whose document count matches `Chord::size()`.

## Errors

Errors from the underlying statistics engine propagate as Pluss errors.

## Practical Notes

The statistics depend on prepared document annotations and the chosen term policy. Run tokenization and, when needed, lemmatization before asking for a vocabulary report. The report is a snapshot: appending documents later does not update an already returned `CorpusStats` value.

## Practical Examples

### Example 1

Report the number of documents.

```cpp
#include <pluss/nlp.h>
#include <iostream>
#include <string>
#include <utility>
#include <vector>

int main() {
  namespace nlp = pluss::ai::nlp;

  nlp::Chord corpus; corpus.append("red blue").append("green");
  std::cout << corpus.describe().doc_count << "\n";
}
```

Output

```text
2
```

### Example 2

Count tokens after a tokenization workflow.

```cpp
#include <pluss/nlp.h>
#include <iostream>
#include <string>
#include <utility>
#include <vector>

int main() {
  namespace nlp = pluss::ai::nlp;

  nlp::Workflow wf{.stages = {nlp::stage::tokenize()}};
  const auto corpus = nlp::Chord::from_texts({"red blue", "green"}, wf);
  std::cout << corpus.describe().token_count << "\n";
}
```

Output

```text
3
```

### Example 3

Inspect the number of distinct corpus terms.

```cpp
#include <pluss/nlp.h>
#include <iostream>
#include <string>
#include <utility>
#include <vector>

int main() {
  namespace nlp = pluss::ai::nlp;

  nlp::Chord corpus; corpus.append("red blue").append("red green");
  std::cout << corpus.describe().unique_term_count << "\n";
}
```

Output

```text
3
```

## See Also

- [`Chord`](../Chord.md) -- the collection and its method index.
- [`tfidf_sparse`](tfidf_sparse.md) -- a related corpus operation.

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
