<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 406f1c536805 -->

# `pluss::ai::nlp::Chord::append`

[Back to `pluss::ai::nlp::Chord`](../Chord.md)

Adds one document at the end.

## Signature

```cpp
pluss::ai::nlp::Chord& pluss::ai::nlp::Chord::append(pluss::ai::nlp::Doc doc);
pluss::ai::nlp::Chord& pluss::ai::nlp::Chord::append(std::string_view text);
```

## What It Does

Stores the document and adds its words to the search index, leaving the rest of the index as it was, so it suits a collection that keeps growing. The form that takes text runs no workflow: the document is searchable but has no tokens or other annotations until you [`process`](process.md) the Chord.

## Parameters

`pluss::ai::nlp::Doc doc`
: A document, usually from a workflow. It is stored with all its annotations.

`std::string_view text`
: Raw text.

## Returns

The Chord itself, so that calls can be chained.

## Errors

It raises no errors of its own.

## Practical Examples

### Example 1

A new document is searchable at once.

<!-- example: NodeB/reference/corpus/append_1.cpp -->
```cpp
#include <pluss/nlp.h>

#include <iostream>

namespace nlp = pluss::ai::nlp;

int main() {
  nlp::Chord chord;
  chord.append("Options hedge market risk.").append("Orchids need shade.");

  std::cout << chord.size() << " documents, " << chord.search("risk").size() << " match risk\n";
  chord.append("A risk review is due.");
  std::cout << chord.size() << " documents, " << chord.search("risk").size() << " match risk\n";
}
```

Output

```text
2 documents, 1 match risk
3 documents, 2 match risk
```
<!-- /example -->

### Example 2

The two forms.

<!-- example: NodeB/reference/corpus/append_2.cpp -->
```cpp
#include <pluss/nlp.h>

#include <iostream>
#include <utility>

namespace nlp = pluss::ai::nlp;

// Splits text into words and sentences.
nlp::Workflow tokenizer() {
  return {.stages = {nlp::stage::tokenize(), nlp::stage::sentencize()}};
}

int main() {
  // Appending a Doc keeps what it carries; appending text stores the text alone.
  nlp::Doc prepared = tokenizer().infer("Checkout times out.");
  prepared.doc_label = "urgent";

  nlp::Chord chord;
  chord.append(std::move(prepared)).append("Search is slow.");

  for (const auto& doc : chord.docs()) {
    std::cout << "label '" << doc.doc_label << "', " << doc.tokens.size() << " tokens\n";
  }
}
```

Output

```text
label 'urgent', 4 tokens
label '', 0 tokens
```
<!-- /example -->

### Example 3

Chaining.

<!-- example: NodeB/reference/corpus/append_3.cpp -->
```cpp
#include <pluss/nlp.h>

#include <iostream>

namespace nlp = pluss::ai::nlp;

int main() {
  // Calls can be chained.
  nlp::Chord chord;
  chord.append("alpha").append("beta").append("gamma");
  std::cout << chord.size() << " " << chord.at(2).text << "\n";
}
```

Output

```text
3 gamma
```
<!-- /example -->

## See Also

- [`process`](process.md)

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="Introduction.html">
    <span class="label">Previous</span>
    <span class="title">Introduction</span>
  </a>
  <a class="next-link" href="at.html">
    <span class="label">Next</span>
    <span class="title">at</span>
  </a>
</div>
<!-- apiref:nav:end -->
