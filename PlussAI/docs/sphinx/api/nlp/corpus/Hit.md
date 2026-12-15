# `pluss::ai::nlp::Chord::Hit`

One result of [`search`](Chord/search.md).

## Fields

### `index`

`std::int64_t`. The document's position in the Chord that was searched.

### `score`

`double`. Its BM25 score. Scores compare documents for one query in one collection; they are not comparable across queries or collections.

## Practical Examples

### Example 1

Read a result.

<!-- example: NodeB/reference/corpus/Hit_1.cpp -->
```cpp
#include <pluss/nlp.h>

#include <iostream>

namespace nlp = pluss::ai::nlp;

int main() {
  nlp::Chord chord;
  chord.append("Options hedge market risk.").append("Orchids need shade.");

  const auto hits = chord.search("risk");
  std::cout << hits.front().index << " " << hits.front().score << "\n";
}
```

Output

```text
0 0.654875
```
<!-- /example -->

### Example 2

Look up the documents.

<!-- example: NodeB/reference/corpus/Hit_2.cpp -->
```cpp
#include <pluss/nlp.h>

#include <iostream>

namespace nlp = pluss::ai::nlp;

int main() {
  nlp::Chord chord;
  chord.append("Options hedge market risk.").append("Orchids need shade.");

  // index points back into the Chord.
  for (const auto& hit : chord.search("shade risk")) std::cout << chord.at(hit.index).text << "\n";
}
```

Output

```text
Orchids need shade.
Options hedge market risk.
```
<!-- /example -->

### Example 3

Map results to your own records.

<!-- example: NodeB/reference/corpus/Hit_3.cpp -->
```cpp
#include <pluss/nlp.h>

#include <iostream>
#include <string>
#include <vector>

namespace nlp = pluss::ai::nlp;

int main() {
  // Keep your own identifiers in the same order as the documents.
  const std::vector<std::string> ids{"R-7", "R-9"};
  nlp::Chord chord;
  chord.append("margin call").append("rate decision");
  for (const auto& hit : chord.search("rate")) std::cout << ids[hit.index] << "\n";
}
```

Output

```text
R-9
```
<!-- /example -->

## See Also

- [`search`](Chord/search.md)
- [`at`](Chord/at.md)
