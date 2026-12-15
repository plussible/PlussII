<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: b0c29c31d8ab -->

# `pluss::ai::nlp::Chord::at`

[Back to `pluss::ai::nlp::Chord`](../Chord.md)

One document by position.

## Signature

```cpp
const pluss::ai::nlp::Doc& pluss::ai::nlp::Chord::at(std::int64_t index) const&;
pluss::ai::nlp::Doc pluss::ai::nlp::Chord::at(std::int64_t index) &&;
```

## What It Does

Returns a read-only reference to a stored document. Use it to look up a [`search`](search.md) hit. The reference stays valid until the Chord is changed. Called on a temporary Chord, such as the result of a filter, it returns a copy of the document.

## Parameters

`std::int64_t index`
: Position in insertion order, from 0.

## Returns

The document.

## Errors

A `pluss::Error` when `index` is negative or not below `size()`.

## Practical Examples

### Example 1

The first and last documents.

<!-- example: NodeB/reference/corpus/at_1.cpp -->
```cpp
#include <pluss/nlp.h>

#include <iostream>

namespace nlp = pluss::ai::nlp;

int main() {
  nlp::Chord chord;
  chord.append("Options hedge market risk.").append("Orchids need shade.");

  std::cout << chord.at(0).text << "\n";
  std::cout << chord.at(chord.size() - 1).text << "\n";
}
```

Output

```text
Options hedge market risk.
Orchids need shade.
```
<!-- /example -->

### Example 2

Annotations come with the document.

<!-- example: NodeB/reference/corpus/at_2.cpp -->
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
  // The stored document keeps its annotations.
  auto docs = tokenizer().infer(std::vector<std::string>{"Banks raised rates."});
  docs[0].doc_label = "finance";
  const nlp::Chord chord(std::move(docs));

  const nlp::Doc& doc = chord.at(0);
  std::cout << doc.doc_label << ", " << doc.tokens.size() << " tokens, first " << doc.tokens.front().orth << "\n";
}
```

Output

```text
finance, 4 tokens, first Banks
```
<!-- /example -->

### Example 3

Positions out of range.

<!-- example: NodeB/reference/corpus/at_3.cpp -->
```cpp
#include <pluss/nlp.h>

#include <iostream>

namespace nlp = pluss::ai::nlp;

int main() {
  nlp::Chord chord;
  chord.append("Options hedge market risk.").append("Orchids need shade.");
  try {
    (void)chord.at(2);
  } catch (const pluss::Error& e) {
    std::cout << e.message() << "\n";
  }
  try {
    (void)chord.at(-1);
  } catch (const pluss::Error& e) {
    std::cout << e.message() << "\n";
  }
}
```

Output

```text
Chord::at: document index is out of range.
Chord::at: document index is out of range.
```
<!-- /example -->

## See Also

- [`docs`](docs.md)

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="append.html">
    <span class="label">Previous</span>
    <span class="title">append</span>
  </a>
  <a class="next-link" href="clear.html">
    <span class="label">Next</span>
    <span class="title">clear</span>
  </a>
</div>
<!-- apiref:nav:end -->
