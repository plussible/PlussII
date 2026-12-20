<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 57913c05170b -->

# Catalog::tfidf

[Back to Catalog API Reference](../../catalog_api_reference)

## Signature

```cpp
pluss::kindle::Catalog pluss::kindle::Catalog::tfidf(std::string_view field) const
```

## What It Does

Weighs the words of each entry of a text key by how rare they are across all entries, and adds the length of each entry's weight vector as `<key>_tfidf_norm`.

## Parameters

| Parameter | Meaning |
|---|---|
| `field` | The key of text. |

## Returns

A new `Catalog` with the key added.

## Errors

Raises `pluss::Error` when the catalog was declared without a value.

## Practical Examples

### Example 1

Each entry gets one number: how distinctive its words are among all entries.

<!-- example: kindle/reference/catalog/tfidf_1.cpp -->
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
  std::cout << data.tfidf("text") << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
kindle::Catalog  keys=4
keys: [text, id, other, text_tfidf_norm]
------------------------------------------------------------------------------------------------------------------------
key                      | kind         | dtype            | cs      | preview                                          
------------------------------------------------------------------------------------------------------------------------
text                     | Note         | Note             | 3       | [Hello, World!, hello again,   Fine   day  ]     
id                       | Series       | Series[float64]  | 3       | [1, 2, 3]                                        
other                    | Note         | Note             | 3       | [hello there, again hello, fine]                 
text_tfidf_norm          | Series       | Series[float64]  | 3       | [1.06358738413, 1.06358738413, 1.19723585292]    
========================================================================================================================
```
<!-- /example -->

### Example 2

The other keys are kept and the new key is added at the end.

<!-- example: kindle/reference/catalog/tfidf_2.cpp -->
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
  const auto weighed = data.tfidf("text");
  std::cout << weighed.nkeys() << "\n";
  return 0;
}
```

Output

```text
4
```
<!-- /example -->

### Example 3

Words that every entry has get the lowest weight; here both entries are the same.

<!-- example: kindle/reference/catalog/tfidf_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({{"t", Stream(pluss::make_note({"a b", "a b"}))},
      {"id", Stream(pluss::make_series({1.0, 2.0}))},
  });
  std::cout << data.tfidf("t") << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
kindle::Catalog  keys=3
keys: [t, id, t_tfidf_norm]
------------------------------------------------------------------------------------------------------------------------
key                      | kind         | dtype            | cs      | preview                                          
------------------------------------------------------------------------------------------------------------------------
t                        | Note         | Note             | 2       | [a b, a b]                                       
id                       | Series       | Series[float64]  | 2       | [1, 2]                                           
t_tfidf_norm             | Series       | Series[float64]  | 2       | [0.707106781187, 0.707106781187]                 
========================================================================================================================
```
<!-- /example -->

### Example 4

An error: the key must exist.

<!-- example: kindle/reference/catalog/tfidf_4.cpp -->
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
    std::cout << data.tfidf("zzz") << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "tfidf: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
tfidf: Catalog::tfidf: unknown key 'zzz'
```
<!-- /example -->

### Example 5

An error: a catalog declared without a value cannot be used.

<!-- example: kindle/reference/catalog/tfidf_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;

int main() {
  Catalog none;
  try {
    std::cout << none.tfidf("text") << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "tfidf: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
tfidf: Catalog: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`keywords`](keywords.md): count words
- [`similarity`](similarity.md): compare two keys

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="tally.html">
    <span class="label">Previous</span>
    <span class="title">tally</span>
  </a>
  <a class="next-link" href="title.html">
    <span class="label">Next</span>
    <span class="title">title</span>
  </a>
</div>
