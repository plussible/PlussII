# `pluss::ai::nlp::Chord::SearchOptions`

How [`search`](Chord/search.md) ranks and limits its results.

## Fields

### `top`

`std::int64_t`, default 10. The most results returned. 0 returns none.

### `k1`

`double`, default 1.2, above 0. How much repeating a word adds. Small values make one occurrence nearly as good as many.

### `b`

`double`, default 0.75, from 0 to 1. How much long documents are held back. 0 ignores length.

### `min_score`

`double`, default 0. Only scores above this are returned.

## Practical Examples

### Example 1

The defaults.

<!-- example: NodeB/reference/corpus/SearchOptions_1.cpp -->
```cpp
#include <pluss/nlp.h>

#include <iostream>

namespace nlp = pluss::ai::nlp;

int main() {
  const nlp::Chord::SearchOptions o;
  std::cout << "top " << o.top << ", k1 " << o.k1 << ", b " << o.b << ", min_score " << o.min_score << "\n";
}
```

Output

```text
top 10, k1 1.2, b 0.75, min_score 0
```
<!-- /example -->

### Example 2

The default limit.

<!-- example: NodeB/reference/corpus/SearchOptions_2.cpp -->
```cpp
#include <pluss/nlp.h>

#include <iostream>

namespace nlp = pluss::ai::nlp;

int main() {
  nlp::Chord chord;
  for (int i = 0; i < 15; ++i) chord.append("risk report");
  std::cout << chord.search("risk").size() << " by default, " << chord.search("risk", {.top = 100}).size() << " with top 100\n";
}
```

Output

```text
10 by default, 15 with top 100
```
<!-- /example -->

### Example 3

Reusing one object.

<!-- example: NodeB/reference/corpus/SearchOptions_3.cpp -->
```cpp
#include <pluss/nlp.h>

#include <iostream>
#include <string>

namespace nlp = pluss::ai::nlp;

int main() {
  // One options object reused across queries.
  nlp::Chord chord;
  chord.append("risk and return").append("risk risk risk").append("return on capital");
  const nlp::Chord::SearchOptions strict{.top = 1, .b = 0.0};
  for (const std::string query : {"risk", "return"}) {
    std::cout << query << " -> " << chord.search(query, strict).front().index << "\n";
  }
}
```

Output

```text
risk -> 1
return -> 0
```
<!-- /example -->

## See Also

- [`search`](Chord/search.md)
- [`Hit`](Hit.md)
