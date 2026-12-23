<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 15240f5a61ae -->

# Catalog::keywords

[Back to Catalog API Reference](../../catalog_api_reference)

## Signature

```cpp
pluss::kindle::Catalog pluss::kindle::Catalog::keywords(std::string_view field, int top_n = 10) const
```

## What It Does

Counts the words of one key of text, over all entries. The result is a catalog with a `keyword` key and a `count` key.

## Parameters

| Parameter | Meaning |
|---|---|
| `field` | The key of text. |
| `top_n` | How many words to keep; default 10. Zero or less keeps every word. |

## Returns

A new `Catalog` with `keyword` and `count`.

## Errors

Raises `pluss::Error` when the catalog was declared without a value.

## Practical Examples

### Example 1

The words of the key, most common first; ties are in alphabetical order.

<!-- example: kindle/reference/catalog/keywords_1.cpp -->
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
  std::cout << data.keywords("text") << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
kindle::Catalog  keys=2
keys: [keyword, count]
------------------------------------------------------------------------------------------------------------------------
key                      | kind         | dtype            | cs      | preview                                          
------------------------------------------------------------------------------------------------------------------------
keyword                  | Note         | Note             | 5       | [hello, again, day, ..., world]                  
count                    | Series       | Series[int64]    | 5       | [2, 1, 1, ..., 1]                                
========================================================================================================================
```
<!-- /example -->

### Example 2

Only the most common two.

<!-- example: kindle/reference/catalog/keywords_2.cpp -->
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
  std::cout << data.keywords("text", 2) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
kindle::Catalog  keys=2
keys: [keyword, count]
------------------------------------------------------------------------------------------------------------------------
key                      | kind         | dtype            | cs      | preview                                          
------------------------------------------------------------------------------------------------------------------------
keyword                  | Note         | Note             | 2       | [hello, again]                                   
count                    | Series       | Series[int64]    | 2       | [2, 1]                                           
========================================================================================================================
```
<!-- /example -->

### Example 3

A `top_n` of 0 keeps every word.

<!-- example: kindle/reference/catalog/keywords_3.cpp -->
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
  std::cout << data.keywords("text", 0) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
kindle::Catalog  keys=2
keys: [keyword, count]
------------------------------------------------------------------------------------------------------------------------
key                      | kind         | dtype            | cs      | preview                                          
------------------------------------------------------------------------------------------------------------------------
keyword                  | Note         | Note             | 5       | [hello, again, day, ..., world]                  
count                    | Series       | Series[int64]    | 5       | [2, 1, 1, ..., 1]                                
========================================================================================================================
```
<!-- /example -->

### Example 4

An error: the key must exist.

<!-- example: kindle/reference/catalog/keywords_4.cpp -->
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
    std::cout << data.keywords("zzz") << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "keywords: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
keywords: Catalog::keywords: unknown key 'zzz'
```
<!-- /example -->

### Example 5

An error: a catalog declared without a value cannot be used.

<!-- example: kindle/reference/catalog/keywords_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;

int main() {
  Catalog none;
  try {
    std::cout << none.keywords("text") << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "keywords: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
keywords: Catalog: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`freq`](freq.md): count whole values
- [`tfidf`](tfidf.md): weigh words by rarity

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="keys.html">
    <span class="label">Previous</span>
    <span class="title">keys</span>
  </a>
  <a class="next-link" href="kindelize.html">
    <span class="label">Next</span>
    <span class="title">kindelize</span>
  </a>
</div>
