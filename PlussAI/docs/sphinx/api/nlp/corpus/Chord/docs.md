<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 3595647addc1 -->
<!-- pluss-hand-authored -->

# `pluss::ai::nlp::Chord::docs`

[Back to `Chord`](../Chord.md)

## Signature

```cpp
const std::vector<Doc>& docs() const noexcept;
```

## What It Does

Exposes the stored document batch for NLP functions that already accept `std::vector<Doc>`. The view is read-only so a caller cannot silently alter text behind the Chord search index. It avoids a second corpus copy when passing documents to a mapper, evaluator, or embedding model.

## Parameters

No parameters.

## Returns

A read-only reference to documents in corpus order.

## Errors

This read does not throw. Do not retain its reference across collection mutation.

## Practical Notes

This is the bridge to the lower-level engines. For example, train an `embed::Embedder` with `model.learn(chord.docs())`, or keep a `vectorize::Mapper` trained on those Docs so future batches use a stable vocabulary. Chord retains ownership throughout those calls.

## Practical Examples

### Example 1

Inspect the text of every document.

```cpp
#include <pluss/nlp.h>
#include <iostream>
#include <string>
#include <utility>
#include <vector>

int main() {
  namespace nlp = pluss::ai::nlp;

  nlp::Chord corpus; corpus.append("alpha").append("beta");
  for (const auto& doc : corpus.docs()) std::cout << doc.text << "\n";
}
```

Output

```text
alpha
beta
```

### Example 2

Pass the batch directly to an existing corpus function.

```cpp
#include <pluss/nlp.h>
#include <iostream>
#include <string>
#include <utility>
#include <vector>

int main() {
  namespace nlp = pluss::ai::nlp;

  nlp::Workflow wf{.stages = {nlp::stage::tokenize()}};
  const auto corpus = nlp::Chord::from_texts({"one two", "three"}, wf);
  std::cout << nlp::vectorize::describe(corpus.docs()).doc_count << "\n";
}
```

Output

```text
2
```

### Example 3

Read the annotation count without copying a Doc.

```cpp
#include <pluss/nlp.h>
#include <iostream>
#include <string>
#include <utility>
#include <vector>

int main() {
  namespace nlp = pluss::ai::nlp;

  nlp::Workflow wf{.stages = {nlp::stage::tokenize()}};
  const auto corpus = nlp::Chord::from_texts({"red blue"}, wf);
  std::cout << corpus.docs().front().tokens.size() << "\n";
}
```

Output

```text
2
```

## See Also

- [`Chord`](../Chord.md) -- the collection and its method index.
- [`append`](append.md) -- a related corpus operation.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="describe.html">
    <span class="label">Previous</span>
    <span class="title">describe</span>
  </a>
  <a class="next-link" href="embed.html">
    <span class="label">Next</span>
    <span class="title">embed</span>
  </a>
</div>
<!-- apiref:nav:end -->
