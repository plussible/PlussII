<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 4e5b7d11b30d -->

# `pluss::ai::nlp::Chord::embed`

[Back to `pluss::ai::nlp::Chord`](../Chord.md)

One vector for each document.

## Signature

```cpp
std::vector<std::vector<double>> pluss::ai::nlp::Chord::embed(const pluss::ai::nlp::embed::Embedder& model) const;
```

## What It Does

Asks a trained [`Embedder`](../../embed/Embedder.md) for a vector for every document, in order. Documents about similar things get similar vectors, also when they share few words. The model is yours: train it first, on these documents or on a larger collection.

## Parameters

`const pluss::ai::nlp::embed::Embedder& model`
: A trained model.

## Returns

A vector per document, each of the model's width.

## Errors

A `pluss::Error` when the model has not been trained.

## Practical Examples

### Example 1

Train, then embed.

<!-- example: NodeB/reference/corpus/embed_1.cpp -->
```cpp
#include <pluss/nlp.h>

#include <iostream>

namespace nlp = pluss::ai::nlp;

// Splits text into words and sentences.
nlp::Workflow tokenizer() {
  return {.stages = {nlp::stage::tokenize(), nlp::stage::sentencize()}};
}

int main() {
  const auto chord = nlp::Chord::from_texts(
      {"Stocks trade in markets.", "Options trade in markets.", "Orchids grow in shade.", "Ferns grow in shade."},
      tokenizer());

  nlp::embed::Embedder model({.width = 8, .window = 2, .negative_samples = 2, .epochs = 40, .batch_size = 16, .seed = 7});
  if (!model.learn(chord.docs()).ok()) return 1;

  const auto vectors = chord.embed(model);

  std::cout << vectors.size() << " vectors of width " << vectors.front().size() << "\n";
}
```

Output

```text
4 vectors of width 8
```
<!-- /example -->

### Example 2

Compare documents.

<!-- example: NodeB/reference/corpus/embed_2.cpp -->
```cpp
#include <pluss/nlp.h>

#include <iostream>

namespace nlp = pluss::ai::nlp;

// Splits text into words and sentences.
nlp::Workflow tokenizer() {
  return {.stages = {nlp::stage::tokenize(), nlp::stage::sentencize()}};
}

int main() {
  const auto chord = nlp::Chord::from_texts(
      {"Stocks trade in markets.", "Options trade in markets.", "Orchids grow in shade.", "Ferns grow in shade."},
      tokenizer());

  nlp::embed::Embedder model({.width = 8, .window = 2, .negative_samples = 2, .epochs = 40, .batch_size = 16, .seed = 7});
  if (!model.learn(chord.docs()).ok()) return 1;

  // Vectors compare documents by the words around their words.
  const auto v = chord.embed(model);
  std::cout << "first with second " << nlp::embed::Embedder::similarity(v[0], v[1]) << "\n";
  std::cout << "first with third  " << nlp::embed::Embedder::similarity(v[0], v[2]) << "\n";
}
```

Output

```text
first with second 0.998074
first with third  -0.143005
```
<!-- /example -->

### Example 3

A model that was not trained.

<!-- example: NodeB/reference/corpus/embed_3.cpp -->
```cpp
#include <pluss/nlp.h>

#include <iostream>

namespace nlp = pluss::ai::nlp;

int main() {
  nlp::Chord chord;
  chord.append("Options hedge market risk.").append("Orchids need shade.");
  const nlp::embed::Embedder untrained;
  try {
    (void)chord.embed(untrained);
  } catch (const pluss::Error& e) {
    std::cout << e.message() << "\n";
  }
}
```

Output

```text
Chord::embed: nlp::embed::Embedder::embed: model has not been trained.
```
<!-- /example -->

## See Also

- [`search`](search.md)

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
