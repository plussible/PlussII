<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: bd715b23bb94 -->

# `pluss::ai::nlp::Chord::docs`

[Back to `pluss::ai::nlp::Chord`](../Chord.md)

All the documents, in order.

## Signature

```cpp
const std::vector<pluss::ai::nlp::Doc>& pluss::ai::nlp::Chord::docs() const& noexcept;
std::vector<pluss::ai::nlp::Doc> pluss::ai::nlp::Chord::docs() && noexcept;
```

## What It Does

Gives read access to the stored documents, for loops and for functions that take a list of documents. It cannot be used to change them, which keeps the search index in step with the text. Called on a temporary Chord, such as the result of a filter, it hands the list over by value, so it can be looped over directly.

## Parameters

It takes none.

## Returns

A reference to the list, or the list itself when the Chord is a temporary.

## Errors

It does not fail.

## Practical Examples

### Example 1

Loop over the documents.

<!-- example: NodeB/reference/corpus/docs_1.cpp -->
```cpp
#include <pluss/nlp.h>

#include <iostream>

namespace nlp = pluss::ai::nlp;

int main() {
  nlp::Chord chord;
  chord.append("Options hedge market risk.").append("Orchids need shade.");

  for (const auto& doc : chord.docs()) std::cout << doc.text << "\n";
}
```

Output

```text
Options hedge market risk.
Orchids need shade.
```
<!-- /example -->

### Example 2

Pass them to another function.

<!-- example: NodeB/reference/corpus/docs_2.cpp -->
```cpp
#include <pluss/nlp.h>

#include <iostream>

namespace nlp = pluss::ai::nlp;

// Splits text into words and sentences.
nlp::Workflow tokenizer() {
  return {.stages = {nlp::stage::tokenize(), nlp::stage::sentencize()}};
}

int main() {
  // Hand the whole batch to a function that takes a list of documents.
  const auto chord = nlp::Chord::from_texts({"Cats run.", "Dogs run."}, tokenizer());
  const auto stats = nlp::vectorize::describe(chord.docs());
  std::cout << stats.doc_count << " documents, " << stats.token_count << " tokens\n";
}
```

Output

```text
2 documents, 4 tokens
```
<!-- /example -->

### Example 3

An empty Chord.

<!-- example: NodeB/reference/corpus/docs_3.cpp -->
```cpp
#include <pluss/nlp.h>

#include <iostream>

namespace nlp = pluss::ai::nlp;

int main() {
  const nlp::Chord chord;
  std::cout << chord.docs().size() << "\n";
}
```

Output

```text
0
```
<!-- /example -->

### Example 4

Looping over the documents of a result.

<!-- example: NodeB/reference/corpus/docs_4.cpp -->
```cpp
#include <pluss/nlp.h>

#include <iostream>

namespace nlp = pluss::ai::nlp;

int main() {
  nlp::Chord chord;
  chord.append("Options hedge market risk.").append("Orchids need shade.");

  // On a temporary Chord the list is returned by value.
  for (const auto& doc : chord.where_label("").docs()) std::cout << doc.text << "\n";
}
```

Output

```text
Options hedge market risk.
Orchids need shade.
```
<!-- /example -->

## See Also

- [`at`](at.md)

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
