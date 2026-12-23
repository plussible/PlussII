<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 0416443e3c60 -->

# Catalog::clean

[Back to Catalog API Reference](../../catalog_api_reference)

## Signature

```cpp
pluss::kindle::Catalog pluss::kindle::Catalog::clean(std::string_view field) const
```

## What It Does

Tidies one key of text: each entry is cut into words, lower-cased, stripped of punctuation and joined with single spaces. Every other key is kept.

## Parameters

| Parameter | Meaning |
|---|---|
| `field` | The key to tidy. A key of numbers is first turned into text. |

## Returns

A new `Catalog` with the key replaced; the original is unchanged.

## Errors

Raises `pluss::Error` when the catalog was declared without a value.

## Practical Examples

### Example 1

Words are lower-cased, punctuation is dropped and spaces are single.

<!-- example: kindle/reference/catalog/clean_1.cpp -->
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
  std::cout << data.clean("text") << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
kindle::Catalog  keys=3
keys: [text, id, other]
------------------------------------------------------------------------------------------------------------------------
key                      | kind         | dtype            | cs      | preview                                          
------------------------------------------------------------------------------------------------------------------------
text                     | Note         | Note             | 3       | [hello world, hello again, fine day]             
id                       | Series       | Series[float64]  | 3       | [1, 2, 3]                                        
other                    | Note         | Note             | 3       | [hello there, again hello, fine]                 
========================================================================================================================
```
<!-- /example -->

### Example 2

Other keys are unchanged.

<!-- example: kindle/reference/catalog/clean_2.cpp -->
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
  const auto cleaned = data.clean("text");
  std::cout << cleaned.keys("id").size() << " " << cleaned.nkeys() << "\n";
  return 0;
}
```

Output

```text
3 3
```
<!-- /example -->

### Example 3

A key of numbers is turned into text.

<!-- example: kindle/reference/catalog/clean_3.cpp -->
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
  std::cout << data.clean("id") << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
kindle::Catalog  keys=3
keys: [text, id, other]
------------------------------------------------------------------------------------------------------------------------
key                      | kind         | dtype            | cs      | preview                                          
------------------------------------------------------------------------------------------------------------------------
text                     | Note         | Note             | 3       | [Hello, World!, hello again,   Fine   day  ]     
id                       | Note         | Note             | 3       | [1, 2, 3]                                        
other                    | Note         | Note             | 3       | [hello there, again hello, fine]                 
========================================================================================================================
```
<!-- /example -->

### Example 4

An error: the key must exist.

<!-- example: kindle/reference/catalog/clean_4.cpp -->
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
    std::cout << data.clean("zzz") << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "clean: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
clean: Catalog::clean: unknown key 'zzz'
```
<!-- /example -->

### Example 5

An error: a catalog declared without a value cannot be used.

<!-- example: kindle/reference/catalog/clean_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;

int main() {
  Catalog none;
  try {
    std::cout << none.clean("text") << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "clean: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
clean: Catalog: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`grep`](grep.md): keep entries by pattern
- [`keywords`](keywords.md): count words

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="cast.html">
    <span class="label">Previous</span>
    <span class="title">cast</span>
  </a>
  <a class="next-link" href="clear_cache.html">
    <span class="label">Next</span>
    <span class="title">clear_cache</span>
  </a>
</div>
