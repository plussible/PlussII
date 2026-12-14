<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: bdf125bf125f -->
<!-- pluss-hand-authored -->

# `pluss::ai::nlp::Chord::search`

[Back to `Chord`](../Chord.md)

## Signature

```cpp
std::vector<Hit> search(std::string_view query) const;
std::vector<Hit> search(std::string_view query, SearchOptions options) const;
```

## What It Does

Ranks documents by BM25 over their original text and returns only matches. The inverted index is updated when documents are appended and rebuilt once after `process()`. Indexed text and queries use the same word splitting and ASCII case folding; repeated query terms count once. A hit contains its corpus index and a relevance score. Score ties are ordered by document position.

## Parameters

`query` is the text to match. `SearchOptions.top` limits result count, `k1` controls term-frequency saturation, `b` controls length normalization, and `min_score` excludes scores at or below its value.

## Returns

A score-descending vector of `Hit`; no match produces an empty vector.

## Errors

Negative `top`, nonpositive `k1`, `b` outside [0,1], negative `min_score`, or nonfinite numeric options raise `pluss::Error`.

## Practical Notes

BM25 weights a term by its rarity in this corpus and saturates the benefit of repetition. `b=0` removes length normalization, while `b=1` applies its full effect. Search is lexical; the embedding example in the user guide shows a separate similarity route for related meanings expressed with different words.

## Practical Examples

### Example 1

Find only documents containing the query word.

```cpp
#include <pluss/nlp.h>
#include <iostream>
#include <string>
#include <utility>
#include <vector>

int main() {
  namespace nlp = pluss::ai::nlp;

  nlp::Chord corpus; corpus.append("risk and options").append("botany");
  const auto hits = corpus.search("RISK");
  std::cout << hits.size() << " " << hits.front().index << "\n";
}
```

Output

```text
1 0
```

### Example 2

Limit results while retaining corpus order on equal scores.

```cpp
#include <pluss/nlp.h>
#include <iostream>
#include <string>
#include <utility>
#include <vector>

int main() {
  namespace nlp = pluss::ai::nlp;

  nlp::Chord corpus; corpus.append("alpha").append("alpha").append("alpha");
  const auto hits = corpus.search("alpha", {.top = 2});
  std::cout << hits[0].index << " " << hits[1].index << "\n";
}
```

Output

```text
0 1
```

### Example 3

Set a score threshold that excludes all matches.

```cpp
#include <pluss/nlp.h>
#include <iostream>
#include <string>
#include <utility>
#include <vector>

int main() {
  namespace nlp = pluss::ai::nlp;

  nlp::Chord corpus; corpus.append("alpha");
  std::cout << corpus.search("alpha", {.min_score = 100.0}).size() << "\n";
}
```

Output

```text
0
```

## See Also

- [`Chord`](../Chord.md) -- the collection and its method index.
- [`where_label`](where_label.md) -- a related corpus operation.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="process.html">
    <span class="label">Previous</span>
    <span class="title">process</span>
  </a>
  <a class="next-link" href="size.html">
    <span class="label">Next</span>
    <span class="title">size</span>
  </a>
</div>
<!-- apiref:nav:end -->
