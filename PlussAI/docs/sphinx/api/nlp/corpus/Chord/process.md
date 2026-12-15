<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 6e5ecf58b33e -->

# `pluss::ai::nlp::Chord::process`

[Back to `pluss::ai::nlp::Chord`](../Chord.md)

Runs a workflow over every stored text.

## Signature

```cpp
pluss::ai::nlp::Chord& pluss::ai::nlp::Chord::process(const pluss::ai::nlp::Workflow& workflow);
```

## What It Does

Takes the text of every document, runs the workflow on them as one batch, and replaces the documents with the results. Annotations and labels that were there before are replaced, including any you set by hand. To add one document without touching the others, run the workflow on it and [`append`](append.md) it.

## Parameters

`const pluss::ai::nlp::Workflow& workflow`
: The stages to run.

## Returns

The Chord itself.

## Errors

A `pluss::Error` raised by a stage is passed on; the Chord is left as it was.

## Practical Examples

### Example 1

Annotate raw documents.

<!-- example: NodeB/reference/corpus/process_1.cpp -->
```cpp
#include <pluss/nlp.h>

#include <iostream>

namespace nlp = pluss::ai::nlp;

// Splits text into words and sentences.
nlp::Workflow tokenizer() {
  return {.stages = {nlp::stage::tokenize(), nlp::stage::sentencize()}};
}

int main() {
  nlp::Chord chord;
  chord.append("Options hedge market risk.").append("Orchids need shade.");

  std::cout << chord.at(0).tokens.size() << " tokens before\n";
  chord.process(tokenizer());
  std::cout << chord.at(0).tokens.size() << " tokens after\n";
}
```

Output

```text
0 tokens before
5 tokens after
```
<!-- /example -->

### Example 2

Labels set by hand are replaced.

<!-- example: NodeB/reference/corpus/process_2.cpp -->
```cpp
#include <pluss/nlp.h>

#include <iostream>

namespace nlp = pluss::ai::nlp;

// Splits text into words and sentences.
nlp::Workflow tokenizer() {
  return {.stages = {nlp::stage::tokenize(), nlp::stage::sentencize()}};
}

int main() {
  // Processing starts again from the text: labels added by hand are lost.
  nlp::Doc doc{.text = "Rates rose."};
  doc.doc_label = "finance";
  nlp::Chord chord({doc});

  chord.process(tokenizer());
  std::cout << "finance documents: " << chord.where_label("finance").size() << "\n";
}
```

Output

```text
finance documents: 0
```
<!-- /example -->

### Example 3

Search is unchanged.

<!-- example: NodeB/reference/corpus/process_3.cpp -->
```cpp
#include <pluss/nlp.h>

#include <iostream>

namespace nlp = pluss::ai::nlp;

// Splits text into words and sentences.
nlp::Workflow tokenizer() {
  return {.stages = {nlp::stage::tokenize(), nlp::stage::sentencize()}};
}

int main() {
  nlp::Chord chord;
  chord.append("Options hedge market risk.").append("Orchids need shade.");

  // Search reads the text, so it finds the same documents before and after.
  std::cout << chord.search("risk").size() << "\n";
  chord.process(tokenizer());
  std::cout << chord.search("risk").size() << "\n";
}
```

Output

```text
1
1
```
<!-- /example -->

## See Also

- [`from_texts`](from_texts.md)
- [`append`](append.md)

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="from_texts.html">
    <span class="label">Previous</span>
    <span class="title">from_texts</span>
  </a>
  <a class="next-link" href="search.html">
    <span class="label">Next</span>
    <span class="title">search</span>
  </a>
</div>
<!-- apiref:nav:end -->
