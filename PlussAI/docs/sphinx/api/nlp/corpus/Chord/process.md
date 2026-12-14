<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: bb52c70c800e -->
<!-- pluss-hand-authored -->

# `pluss::ai::nlp::Chord::process`

[Back to `Chord`](../Chord.md)

## Signature

```cpp
Chord& process(const Workflow& workflow);
```

## What It Does

Runs a workflow over the stored original text as one batch and replaces the stored Docs with its outputs. This is how raw appended text gains tokens, sentence spans, lemmas, and learned annotations. Because a new result batch is computed before replacement, a failing stage leaves the previous collection intact. Existing manually attached annotations are replaced by the workflow output.

## Parameters

`workflow` is the borrowed pipeline to apply. Its stage order controls what annotations are produced.

## Returns

A reference to this Chord with newly processed Docs; search remains available.

## Errors

A workflow-stage Pluss error propagates without replacing the existing collection.

## Practical Notes

A whole-corpus rerun is useful when a pipeline configuration changes or raw items need annotation. If people or another system attached labels manually, save them separately before processing or annotate each new Doc before `append()`. Search is rebuilt from original text after the replacement.

## Practical Examples

### Example 1

Tokenize raw text after insertion.

```cpp
#include <pluss/nlp.h>
#include <iostream>
#include <string>
#include <utility>
#include <vector>

int main() {
  namespace nlp = pluss::ai::nlp;

  nlp::Chord corpus; corpus.append("red blue");
  nlp::Workflow wf{.stages = {nlp::stage::tokenize()}}; corpus.process(wf);
  std::cout << corpus.at(0).tokens.size() << "\n";
}
```

Output

```text
2
```

### Example 2

Run an expanded pipeline to add sentence spans.

```cpp
#include <pluss/nlp.h>
#include <iostream>
#include <string>
#include <utility>
#include <vector>

int main() {
  namespace nlp = pluss::ai::nlp;

  nlp::Chord corpus; corpus.append("First. Second.");
  nlp::Workflow wf{.stages = {nlp::stage::tokenize(), nlp::stage::sentencize()}}; corpus.process(wf);
  std::cout << corpus.at(0).sentences.size() << "\n";
}
```

Output

```text
2
```

### Example 3

Processing an empty collection keeps it empty.

```cpp
#include <pluss/nlp.h>
#include <iostream>
#include <string>
#include <utility>
#include <vector>

int main() {
  namespace nlp = pluss::ai::nlp;

  nlp::Chord corpus; nlp::Workflow wf{.stages = {nlp::stage::tokenize()}};
  corpus.process(wf);
  std::cout << corpus.empty() << "\n";
}
```

Output

```text
1
```

## See Also

- [`Chord`](../Chord.md) -- the collection and its method index.
- [`clear`](clear.md) -- a related corpus operation.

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
