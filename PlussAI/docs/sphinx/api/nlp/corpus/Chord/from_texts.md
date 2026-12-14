<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: eeae3d44bcdf -->
<!-- pluss-hand-authored -->

# `pluss::ai::nlp::Chord::from_texts`

[Back to `Chord`](../Chord.md)

## Signature

```cpp
static Chord from_texts(const std::vector<std::string>& texts, const Workflow& workflow);
```

## What It Does

Runs one workflow over a batch of strings and stores the resulting annotated Docs in input order. This is the shortest route from raw text to a searchable corpus. The workflow is borrowed for this call; Chord retains the resulting documents, not the workflow or its trainable stages. Search indexing is built once after inference.

## Parameters

`texts` is an ordered vector of owned strings. `workflow` supplies the language and ordered annotation stages. A workflow with no stages still creates Docs with their original text.

## Returns

A new Chord. Its size equals the number of input strings, including empty strings.

## Errors

Any error from a workflow stage propagates as a Pluss error. The input vector is unchanged.

## Practical Notes

A workflow is applied in one batch call, and result position matches input position. Keep external IDs in a parallel record array or attach them in an application-owned wrapper after inference. The Chord will index raw text regardless of which annotation stages the workflow ran.

## Practical Examples

### Example 1

Tokenize two inputs and keep their order.

```cpp
#include <pluss/nlp.h>
#include <iostream>
#include <string>
#include <utility>
#include <vector>

int main() {
  namespace nlp = pluss::ai::nlp;

  nlp::Workflow wf{.stages = {nlp::stage::tokenize()}};
  const auto corpus = nlp::Chord::from_texts({"Cats run.", "Dogs rest."}, wf);
  std::cout << corpus.size() << " " << corpus.at(0).tokens.front().orth << "\n";
}
```

Output

```text
2 Cats
```

### Example 2

Sentence segmentation is already present when the Chord is returned.

```cpp
#include <pluss/nlp.h>
#include <iostream>
#include <string>
#include <utility>
#include <vector>

int main() {
  namespace nlp = pluss::ai::nlp;

  nlp::Workflow wf{.stages = {nlp::stage::tokenize(), nlp::stage::sentencize()}};
  const auto corpus = nlp::Chord::from_texts({"One. Two."}, wf);
  std::cout << corpus.at(0).sentences.size() << "\n";
}
```

Output

```text
2
```

### Example 3

An empty input makes an empty, searchable collection.

```cpp
#include <pluss/nlp.h>
#include <iostream>
#include <string>
#include <utility>
#include <vector>

int main() {
  namespace nlp = pluss::ai::nlp;

  nlp::Workflow wf{.stages = {nlp::stage::tokenize()}};
  const auto corpus = nlp::Chord::from_texts({}, wf);
  std::cout << corpus.empty() << " " << corpus.search("cat").size() << "\n";
}
```

Output

```text
1 0
```

## See Also

- [`Chord`](../Chord.md) -- the collection and its method index.
- [`size`](size.md) -- a related corpus operation.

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
