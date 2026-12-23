<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 365590ab70b6 -->

# Catalog::grep

[Back to Catalog API Reference](../../catalog_api_reference)

## Signature

```cpp
pluss::kindle::Catalog pluss::kindle::Catalog::grep(std::string_view field, std::string_view pattern) const
```

## What It Does

Keeps the entries whose text contains a pattern, ignoring capitals. Every key is cut to the same entries.

## Parameters

| Parameter | Meaning |
|---|---|
| `field` | The key of text that is searched. |
| `pattern` | The text to look for; it is a plain piece of text, not an expression. |

## Returns

A new `Catalog`.

## Errors

Raises `pluss::Error` when the catalog was declared without a value.

## Practical Examples

### Example 1

Keep the entries whose text holds the pattern; capitals do not matter.

<!-- example: kindle/reference/catalog/grep_1.cpp -->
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
  std::cout << data.grep("text", "HELLO") << "\n";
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
text                     | Note         | Note             | 2       | [Hello, World!, hello again]                     
id                       | Series       | Series[float64]  | 2       | [1, 2]                                           
other                    | Note         | Note             | 2       | [hello there, again hello]                       
========================================================================================================================
```
<!-- /example -->

### Example 2

A pattern nothing holds gives an empty catalog.

<!-- example: kindle/reference/catalog/grep_2.cpp -->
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
  std::cout << data.grep("text", "zzz") << "\n";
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
text                     | Note         | Note             | 0       | []                                               
id                       | Series       | Series[float64]  | 0       | []                                               
other                    | Note         | Note             | 0       | []                                               
========================================================================================================================
```
<!-- /example -->

### Example 3

An empty pattern holds in every entry.

<!-- example: kindle/reference/catalog/grep_3.cpp -->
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
  std::cout << data.grep("text", "") << "\n";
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
id                       | Series       | Series[float64]  | 3       | [1, 2, 3]                                        
other                    | Note         | Note             | 3       | [hello there, again hello, fine]                 
========================================================================================================================
```
<!-- /example -->

### Example 4

An error: the key must exist.

<!-- example: kindle/reference/catalog/grep_4.cpp -->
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
    std::cout << data.grep("zzz", "a") << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "grep: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
grep: Catalog::grep: unknown key 'zzz'
```
<!-- /example -->

### Example 5

An error: a catalog declared without a value cannot be used.

<!-- example: kindle/reference/catalog/grep_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;

int main() {
  Catalog none;
  try {
    std::cout << none.grep("text", "a") << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "grep: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
grep: Catalog: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`query`](query.md): keep entries by any test
- [`clean`](clean.md): tidy the text

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="get.html">
    <span class="label">Previous</span>
    <span class="title">get</span>
  </a>
  <a class="next-link" href="group.html">
    <span class="label">Next</span>
    <span class="title">group</span>
  </a>
</div>
