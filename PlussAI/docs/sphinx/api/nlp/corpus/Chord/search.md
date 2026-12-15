<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 52b377408688 -->

# `pluss::ai::nlp::Chord::search`

[Back to `pluss::ai::nlp::Chord`](../Chord.md)

Ranks documents against a query.

## Signature

```cpp
std::vector<pluss::ai::nlp::Chord::Hit> pluss::ai::nlp::Chord::search(std::string_view query) const;
std::vector<pluss::ai::nlp::Chord::Hit> pluss::ai::nlp::Chord::search(
    std::string_view query, pluss::ai::nlp::Chord::SearchOptions options) const;
```

## What It Does

Scores each document that contains a word of the query with the BM25 formula and returns the best ones. It compares words,
not meanings: text is split into words and ASCII letters are compared without case, a word repeated in the query counts
once, and documents without any query word are left out. It reads the original text, so it works whether or not the
documents were processed. To compare by meaning, use [`embed`](embed.md).

For a query word {math}`q` found in {math}`n_q` of the {math}`N` documents, a document of length {math}`L` that contains it {math}`f` times gains

```{math}
\ln\left(1 + \frac{N - n_q + 0.5}{n_q + 0.5}\right) \frac{f\,(k_1 + 1)}{f + k_1\,(1 - b + b\,L / \bar{L})}
```

where {math}`\bar{L}` is the average length.

## Parameters

`std::string_view query`
: The words to look for.

`pluss::ai::nlp::Chord::SearchOptions options`
: Result limit, ranking constants and threshold. See [`SearchOptions`](../SearchOptions.md).

## Returns

A list of [`Hit`](../Hit.md), highest score first. Equal scores keep document order. No match gives an empty list.

## Errors

A `pluss::Error` when `top` or `min_score` is negative, `k1` is not positive, `b` is outside `[0, 1]`, or a number is not finite.

## Practical Examples

### Example 1

Rank four notes.

<!-- example: NodeB/reference/corpus/search_1.cpp -->
```cpp
#include <pluss/nlp.h>

#include <iostream>
#include <vector>

namespace nlp = pluss::ai::nlp;

int main() {
  nlp::Chord chord;
  chord.append("Options hedge market risk.");
  chord.append("Risk, risk and more risk: the desk reviews risk limits and reporting lines every single week.");
  chord.append("Orchids need shade.");
  chord.append("The market closed higher.");
  const auto show = [&](const std::vector<nlp::Chord::Hit>& hits) {
    for (const auto& hit : hits) std::cout << "  " << hit.index << " " << hit.score << "\n";
  };

  std::cout << "market risk\n";
  show(chord.search("market risk"));
}
```

Output

```text
market risk
  0 1.66355
  1 0.948139
  3 0.831777
```
<!-- /example -->

### Example 2

Case, repeats and a word that is nowhere.

<!-- example: NodeB/reference/corpus/search_2.cpp -->
```cpp
#include <pluss/nlp.h>

#include <iostream>

namespace nlp = pluss::ai::nlp;

int main() {
  nlp::Chord chord;
  chord.append("Options hedge market risk.");
  chord.append("Risk, risk and more risk: the desk reviews risk limits and reporting lines every single week.");
  chord.append("Orchids need shade.");
  chord.append("The market closed higher.");

  // Case is ignored and a word repeated in the query counts once.
  std::cout << chord.search("risk").front().score << "\n";
  std::cout << chord.search("RISK Risk risk").front().score << "\n";
  std::cout << chord.search("volcano").size() << " matches for volcano\n";
}
```

Output

```text
0.948139
0.948139
0 matches for volcano
```
<!-- /example -->

### Example 3

Limiting the number of results.

<!-- example: NodeB/reference/corpus/search_3.cpp -->
```cpp
#include <pluss/nlp.h>

#include <iostream>

namespace nlp = pluss::ai::nlp;

int main() {
  nlp::Chord chord;
  chord.append("Options hedge market risk.");
  chord.append("Risk, risk and more risk: the desk reviews risk limits and reporting lines every single week.");
  chord.append("Orchids need shade.");
  chord.append("The market closed higher.");

  std::cout << chord.search("risk market", {.top = 2}).size() << "\n";
  std::cout << chord.search("risk market", {.top = 0}).size() << "\n";
}
```

Output

```text
2
0
```
<!-- /example -->

### Example 4

The effect of `k1`.

<!-- example: NodeB/reference/corpus/search_4.cpp -->
```cpp
#include <pluss/nlp.h>

#include <iostream>
#include <vector>

namespace nlp = pluss::ai::nlp;

int main() {
  nlp::Chord chord;
  chord.append("Options hedge market risk.");
  chord.append("Risk, risk and more risk: the desk reviews risk limits and reporting lines every single week.");
  chord.append("Orchids need shade.");
  chord.append("The market closed higher.");
  const auto show = [&](const std::vector<nlp::Chord::Hit>& hits) {
    for (const auto& hit : hits) std::cout << "  " << hit.index << " " << hit.score << "\n";
  };

  // k1 sets how much repeating a word adds.
  for (const double k1 : {0.1, 1.2, 5.0}) {
    std::cout << "k1 " << k1 << "\n";
    show(chord.search("risk", {.k1 = k1}));
  }
}
```

Output

```text
k1 0.1
  1 0.725674
  0 0.712951
k1 1.2
  1 0.948139
  0 0.831777
k1 5
  1 1.17658
  0 0.929937
```
<!-- /example -->

### Example 5

The effect of `b`.

<!-- example: NodeB/reference/corpus/search_5.cpp -->
```cpp
#include <pluss/nlp.h>

#include <iostream>
#include <vector>

namespace nlp = pluss::ai::nlp;

int main() {
  nlp::Chord chord;
  chord.append("Options hedge market risk.");
  chord.append("Risk, risk and more risk: the desk reviews risk limits and reporting lines every single week.");
  chord.append("Orchids need shade.");
  chord.append("The market closed higher.");
  const auto show = [&](const std::vector<nlp::Chord::Hit>& hits) {
    for (const auto& hit : hits) std::cout << "  " << hit.index << " " << hit.score << "\n";
  };

  // b sets how much a long document is held back.
  for (const double b : {0.0, 0.75, 1.0}) {
    std::cout << "b " << b << "\n";
    show(chord.search("risk", {.b = b}));
  }
}
```

Output

```text
b 0
  1 1.17302
  0 0.693147
b 0.75
  1 0.948139
  0 0.831777
b 1
  0 0.891189
  1 0.891189
```
<!-- /example -->

### Example 6

A score threshold.

<!-- example: NodeB/reference/corpus/search_6.cpp -->
```cpp
#include <pluss/nlp.h>

#include <iostream>
#include <vector>

namespace nlp = pluss::ai::nlp;

int main() {
  nlp::Chord chord;
  chord.append("Options hedge market risk.");
  chord.append("Risk, risk and more risk: the desk reviews risk limits and reporting lines every single week.");
  chord.append("Orchids need shade.");
  chord.append("The market closed higher.");
  const auto show = [&](const std::vector<nlp::Chord::Hit>& hits) {
    for (const auto& hit : hits) std::cout << "  " << hit.index << " " << hit.score << "\n";
  };

  // Only scores above min_score are returned.
  show(chord.search("market risk", {.min_score = 0.9}));
}
```

Output

```text
  0 1.66355
  1 0.948139
```
<!-- /example -->

### Example 7

Options that are refused.

<!-- example: NodeB/reference/corpus/search_7.cpp -->
```cpp
#include <pluss/nlp.h>

#include <iostream>

namespace nlp = pluss::ai::nlp;

int main() {
  nlp::Chord chord;
  chord.append("Options hedge market risk.").append("Orchids need shade.");
  const auto attempt = [&](const nlp::Chord::SearchOptions& options) {
    try {
      (void)chord.search("risk", options);
    } catch (const pluss::Error& e) {
      std::cout << e.message() << "\n";
    }
  };
  attempt({.top = -1});
  attempt({.k1 = 0.0});
  attempt({.b = 2.0});
  attempt({.min_score = -1.0});
}
```

Output

```text
Chord::search: top must be nonnegative, k1 positive, b in [0, 1], and min_score nonnegative; all scores must be finite.
Chord::search: top must be nonnegative, k1 positive, b in [0, 1], and min_score nonnegative; all scores must be finite.
Chord::search: top must be nonnegative, k1 positive, b in [0, 1], and min_score nonnegative; all scores must be finite.
Chord::search: top must be nonnegative, k1 positive, b in [0, 1], and min_score nonnegative; all scores must be finite.
```
<!-- /example -->

## See Also

- [`SearchOptions`](../SearchOptions.md)
- [`Hit`](../Hit.md)

<!-- apiref:nav:start -->
<div class="pluss-inline-prev-next">
  <a class="prev-link" href="process.html">
    <span class="label">Previous</span>
    <span class="title">process</span>
  </a>
  <a class="next-link" href="size.html">
    <span class="label">Next</span>
    <span class="title">size</span>
  </a>
</div>
<!-- apiref:nav:end -->
