<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 65288814e7e1 -->

# Catalog::featurize

[Back to Catalog API Reference](../../catalog_api_reference)

## Signature

```cpp
pluss::kindle::Catalog pluss::kindle::Catalog::featurize(std::string_view field) const
```

## What It Does

Adds two keys that describe one key of text: `<key>_char_len`, the length of each entry in characters, and `<key>_word_count`, the number of words.

## Parameters

| Parameter | Meaning |
|---|---|
| `field` | The key of text to describe. |

## Returns

A new `Catalog` with the two keys added.

## Errors

Raises `pluss::Error` when the catalog was declared without a value.

## Practical Examples

### Example 1

Two keys are added: the length in characters and the number of words.

<!-- example: kindle/reference/catalog/featurize_1.cpp -->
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
  std::cout << data.featurize("text") << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
kindle::Catalog  keys=5
keys: [text, id, other, text_char_len, text_word_count]
------------------------------------------------------------------------------------------------------------------------
key                      | kind         | dtype            | cs      | preview                                          
------------------------------------------------------------------------------------------------------------------------
text                     | Note         | Note             | 3       | [Hello, World!, hello again,   Fine   day  ]     
id                       | Series       | Series[float64]  | 3       | [1, 2, 3]                                        
other                    | Note         | Note             | 3       | [hello there, again hello, fine]                 
text_char_len            | Series       | Series[int64]    | 3       | [13, 11, 14]                                     
text_word_count          | Series       | Series[int64]    | 3       | [2, 2, 2]                                        
========================================================================================================================
```
<!-- /example -->

### Example 2

The original key is kept as it is.

<!-- example: kindle/reference/catalog/featurize_2.cpp -->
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
  const auto featured = data.featurize("text");
  std::cout << featured.get("text")->size() << " " << featured.nkeys() << "\n";
  return 0;
}
```

Output

```text
3 5
```
<!-- /example -->

### Example 3

An error: the key must exist.

<!-- example: kindle/reference/catalog/featurize_3.cpp -->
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
    std::cout << data.featurize("zzz") << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "featurize: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
featurize: Catalog::featurize: unknown key 'zzz'
```
<!-- /example -->

### Example 4

An error: a catalog declared without a value cannot be used.

<!-- example: kindle/reference/catalog/featurize_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;

int main() {
  Catalog none;
  try {
    std::cout << none.featurize("text") << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "featurize: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
featurize: Catalog: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`stats`](stats.md): summaries over all entries
- [`clean`](clean.md): tidy the text

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="factor.html">
    <span class="label">Previous</span>
    <span class="title">factor</span>
  </a>
  <a class="next-link" href="ffill.html">
    <span class="label">Next</span>
    <span class="title">ffill</span>
  </a>
</div>
