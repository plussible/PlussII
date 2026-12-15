<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 079a05cb1dd0 -->

# `pluss::ai::nlp::Chord::from_texts`

[Back to `pluss::ai::nlp::Chord`](../Chord.md)

Builds a Chord by running a workflow over a list of texts.

## Signature

```cpp
static pluss::ai::nlp::Chord pluss::ai::nlp::Chord::from_texts(
    const std::vector<std::string>& texts, const pluss::ai::nlp::Workflow& workflow);
```

## What It Does

Runs the workflow over all the texts as one batch, keeps the resulting `Doc` objects in input order and indexes their text once. Use it when you start from raw strings. When you already hold `Doc` objects, pass them to the constructor.

## Parameters

`const std::vector<std::string>& texts`
: The raw texts, one per document.

`const pluss::ai::nlp::Workflow& workflow`
: The stages to run. It decides which annotations the documents carry.

## Returns

A new Chord.

## Errors

A `pluss::Error` raised by a stage of the workflow is passed on.

## Practical Examples

### Example 1

Build from two strings and read the documents.

<!-- example: NodeB/reference/corpus/from_texts_1.cpp -->
```cpp
#include <pluss/nlp.h>

#include <iostream>

namespace nlp = pluss::ai::nlp;

// Splits text into words and sentences.
nlp::Workflow tokenizer() {
  return {.stages = {nlp::stage::tokenize(), nlp::stage::sentencize()}};
}

int main() {
  const auto chord = nlp::Chord::from_texts({"Cats chase mice.", "Dogs chase cats."}, tokenizer());

  std::cout << chord.size() << " documents\n";
  for (const auto& doc : chord.docs()) std::cout << doc.tokens.size() << " tokens: " << doc.text << "\n";
}
```

Output

```text
2 documents
4 tokens: Cats chase mice.
4 tokens: Dogs chase cats.
```
<!-- /example -->

### Example 2

The stages decide the annotations.

<!-- example: NodeB/reference/corpus/from_texts_2.cpp -->
```cpp
#include <pluss/nlp.h>

#include <iostream>
#include <string>
#include <vector>

namespace nlp = pluss::ai::nlp;

// Splits text into words and sentences.
nlp::Workflow tokenizer() {
  return {.stages = {nlp::stage::tokenize(), nlp::stage::sentencize()}};
}

int main() {
  // The workflow's stages decide which annotations every document gets.
  const std::vector<std::string> texts{"Rates rose. Markets fell."};
  const nlp::Workflow words{.stages = {nlp::stage::tokenize()}};

  std::cout << "tokenize only: " << nlp::Chord::from_texts(texts, words).at(0).sentences.size() << " sentences\n";
  std::cout << "with sentences: " << nlp::Chord::from_texts(texts, tokenizer()).at(0).sentences.size() << " sentences\n";
}
```

Output

```text
tokenize only: 0 sentences
with sentences: 2 sentences
```
<!-- /example -->

### Example 3

An empty list.

<!-- example: NodeB/reference/corpus/from_texts_3.cpp -->
```cpp
#include <pluss/nlp.h>

#include <iostream>

namespace nlp = pluss::ai::nlp;

// Splits text into words and sentences.
nlp::Workflow tokenizer() {
  return {.stages = {nlp::stage::tokenize(), nlp::stage::sentencize()}};
}

int main() {
  // No texts give an empty, usable Chord.
  const auto chord = nlp::Chord::from_texts({}, tokenizer());
  std::cout << chord.empty() << " " << chord.search("cat").size() << "\n";
}
```

Output

```text
1 0
```
<!-- /example -->

## See Also

- [`process`](process.md)
- [`Workflow`](../../workflow/Workflow.md)

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="empty.html">
    <span class="label">Previous</span>
    <span class="title">empty</span>
  </a>
  <a class="next-link" href="process.html">
    <span class="label">Next</span>
    <span class="title">process</span>
  </a>
</div>
<!-- apiref:nav:end -->
