<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 367cbc6c0a96 -->

# Catalog::similarity

[Back to Catalog API Reference](../../catalog_api_reference)

## Signature

```cpp
pluss::kindle::Catalog pluss::kindle::Catalog::similarity(std::string_view field1, std::string_view field2, std::string_view method = "cosine") const
```

## What It Does

Compares two keys of text entry by entry: 1 means the same words, 0 no word in common. The result is added as `<first>__<second>_similarity`.

## Parameters

| Parameter | Meaning |
|---|---|
| `field1` | The first key of text. |
| `field2` | The second key of text. |
| `method` | How the words are compared; only `cosine` (default). |

## Returns

A new `Catalog` with the key added.

## Errors

Raises `pluss::Error` when the catalog was declared without a value.

## Practical Examples

### Example 1

Cosine similarity of the words of two keys, entry by entry.

<!-- example: kindle/reference/catalog/similarity_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"text", Stream(pluss::make_note({"Hello, World!", "hello again", "  Fine   day  "}))},
      {"id", Stream(pluss::make_series({1.0, 2.0, 3.0}))},
      {"other", Stream(pluss::make_note({"hello there", "again hello", "fine"}))},
  });
  std::cout << data.similarity("text", "other") << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
kindle::Catalog  keys=4
keys: [text, id, other, text__other_similarity]
------------------------------------------------------------------------------------------------------------------------
key                      | kind         | dtype            | cs      | preview                                          
------------------------------------------------------------------------------------------------------------------------
text                     | Note         | Note             | 3       | [Hello, World!, hello again,   Fine   day  ]     
id                       | Series       | Series[float64]  | 3       | [1, 2, 3]                                        
other                    | Note         | Note             | 3       | [hello there, again hello, fine]                 
text__other_similarity   | Series       | Series[float64]  | 3       | [0.5, 1, 0.707106781187]                         
========================================================================================================================
```
<!-- /example -->

### Example 2

The method may be named; `cosine` is the one that exists.

<!-- example: kindle/reference/catalog/similarity_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"text", Stream(pluss::make_note({"Hello, World!", "hello again", "  Fine   day  "}))},
      {"id", Stream(pluss::make_series({1.0, 2.0, 3.0}))},
      {"other", Stream(pluss::make_note({"hello there", "again hello", "fine"}))},
  });
  std::cout << data.similarity("text", "other", "cosine") << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
kindle::Catalog  keys=4
keys: [text, id, other, text__other_similarity]
------------------------------------------------------------------------------------------------------------------------
key                      | kind         | dtype            | cs      | preview                                          
------------------------------------------------------------------------------------------------------------------------
text                     | Note         | Note             | 3       | [Hello, World!, hello again,   Fine   day  ]     
id                       | Series       | Series[float64]  | 3       | [1, 2, 3]                                        
other                    | Note         | Note             | 3       | [hello there, again hello, fine]                 
text__other_similarity   | Series       | Series[float64]  | 3       | [0.5, 1, 0.707106781187]                         
========================================================================================================================
```
<!-- /example -->

### Example 3

The new key is named after both keys.

<!-- example: kindle/reference/catalog/similarity_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"text", Stream(pluss::make_note({"Hello, World!", "hello again", "  Fine   day  "}))},
      {"id", Stream(pluss::make_series({1.0, 2.0, 3.0}))},
      {"other", Stream(pluss::make_note({"hello there", "again hello", "fine"}))},
  });
  const auto compared = data.similarity("text", "other");
  std::cout << compared.keys().back() << "\n";
  return 0;
}
```

Output

```text
text__other_similarity
```
<!-- /example -->

### Example 4

An error: only the cosine method exists.

<!-- example: kindle/reference/catalog/similarity_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"text", Stream(pluss::make_note({"Hello, World!", "hello again", "  Fine   day  "}))},
      {"id", Stream(pluss::make_series({1.0, 2.0, 3.0}))},
      {"other", Stream(pluss::make_note({"hello there", "again hello", "fine"}))},
  });
  try {
    std::cout << data.similarity("text", "other", "jaccard") << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "similarity: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
similarity: Catalog::similarity currently supports only method='cosine'
```
<!-- /example -->

### Example 5

An error: the key must exist.

<!-- example: kindle/reference/catalog/similarity_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"text", Stream(pluss::make_note({"Hello, World!", "hello again", "  Fine   day  "}))},
      {"id", Stream(pluss::make_series({1.0, 2.0, 3.0}))},
      {"other", Stream(pluss::make_note({"hello there", "again hello", "fine"}))},
  });
  try {
    std::cout << data.similarity("text", "zzz") << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "similarity: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
similarity: Catalog::similarity: unknown key 'zzz'
```
<!-- /example -->

### Example 6

An error: a catalog declared without a value cannot be used.

<!-- example: kindle/reference/catalog/similarity_6.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;

int main() {
  Catalog none;
  try {
    std::cout << none.similarity("text", "other") << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "similarity: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
similarity: Catalog: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`tfidf`](tfidf.md): weigh words
- [`keywords`](keywords.md): count words

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="shuffle.html">
    <span class="label">Previous</span>
    <span class="title">shuffle</span>
  </a>
  <a class="next-link" href="skew.html">
    <span class="label">Next</span>
    <span class="title">skew</span>
  </a>
</div>
