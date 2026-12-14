<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 7dc709064598 -->
<!-- pluss-hand-authored -->

# `pluss::ai::nlp::Chord::embed`

[Back to `Chord`](../Chord.md)

## Signature

```cpp
std::vector<std::vector<double>> embed(const embed::Embedder& model) const;
```

## What It Does

Delegates document-vector construction to an existing, trained static embedding model. The output has one vector per Doc in corpus order. Chord does not train or store the model; training remains an explicit `Embedder::learn(chord.docs())` step. A caller can therefore embed a filtered subcorpus with the same learned vocabulary.

## Parameters

`model` is an already trained `embed::Embedder` whose options decide vocabulary, token handling, and vector width.

## Returns

A vector of document vectors, in Chord order.

## Errors

An untrained model or embedding failure is translated to `pluss::Error`.

## Practical Notes

The model controls vector dimensionality and token-vocabulary coverage. It may yield a weak vector for text outside its training vocabulary; evaluate vector quality on the target corpus before treating cosine neighbors as relevant. A filtered Chord can use the same model without retraining it.

## Practical Examples

### Example 1

Train a small model and embed both Docs.

```cpp
#include <pluss/nlp.h>
#include <iostream>
#include <string>
#include <utility>
#include <vector>

int main() {
  namespace nlp = pluss::ai::nlp;

  nlp::Workflow wf{.stages = {nlp::stage::tokenize()}};
  const auto corpus = nlp::Chord::from_texts({"red blue", "blue green"}, wf);
  nlp::embed::Embedder model({.width = 4, .epochs = 1, .seed = 7});
  if (!model.learn(corpus.docs()).ok()) return 1;
  std::cout << corpus.embed(model).size() << "\n";
}
```

Output

```text
2
```

### Example 2

The output width follows the embedding model.

```cpp
#include <pluss/nlp.h>
#include <iostream>
#include <string>
#include <utility>
#include <vector>

int main() {
  namespace nlp = pluss::ai::nlp;

  nlp::Workflow wf{.stages = {nlp::stage::tokenize()}};
  const auto corpus = nlp::Chord::from_texts({"red blue", "blue green"}, wf);
  nlp::embed::Embedder model({.width = 6, .epochs = 1, .seed = 7});
  if (!model.learn(corpus.docs()).ok()) return 1;
  std::cout << corpus.embed(model).front().size() << "\n";
}
```

Output

```text
6
```

### Example 3

An untrained model fails as a Pluss error.

```cpp
#include <pluss/nlp.h>
#include <iostream>
#include <string>
#include <utility>
#include <vector>

int main() {
  namespace nlp = pluss::ai::nlp;

  nlp::Chord corpus; corpus.append("red blue");
  try { (void)corpus.embed(nlp::embed::Embedder{}); }
  catch (const pluss::Error&) { std::cout << "model not trained\n"; }
}
```

Output

```text
model not trained
```

## See Also

- [`Chord`](../Chord.md) -- the collection and its method index.
- [`from_texts`](from_texts.md) -- a related corpus operation.

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="docs.html">
    <span class="label">Previous</span>
    <span class="title">docs</span>
  </a>
  <a class="next-link" href="empty.html">
    <span class="label">Next</span>
    <span class="title">empty</span>
  </a>
</div>
<!-- apiref:nav:end -->
