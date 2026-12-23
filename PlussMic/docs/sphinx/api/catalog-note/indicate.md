<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 44a1f1be5f25 -->

# CatalogNoteAccessor::indicate

[Back to CatalogNoteAccessor API Reference](../../catalog_note_accessor_api_reference)

## Signature

```cpp
pluss::kindle::Catalog pluss::kindle::CatalogNoteAccessor::indicate(std::string_view delimiter = "|", std::string prefix = "") const
```

## What It Does

Reads the text of each key as a list of items and returns one new key for each distinct item, true where the item is in the text and false elsewhere.

## Parameters

| Parameter | Meaning |
|---|---|
| `delimiter` | The text that separates the items. Default `"|"`. |
| `prefix` | The start of each new key name; the item follows. Default empty. |

## Returns

A `Catalog`

## Errors

Raises `pluss::Error` when the catalog selects other than one key or the key does not hold text, and when the key was declared without a value.

## Practical Examples

### Example 1

One true-or-false key for each item that appears.

<!-- example: kindle/reference/catalog_note/indicate_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({{"text", Stream(pluss::make_note({"red|blue", "blue", "green|red"}))}, {"n", Stream(pluss::make_series({1.0, 1.0, 1.0}))}});
  std::cout << data.keys({"text"}).nt().indicate() << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
kindle::Catalog  keys=3
keys: [blue, green, red]
------------------------------------------------------------------------------------------------------------------------
key                      | kind         | dtype            | cs      | preview                                          
------------------------------------------------------------------------------------------------------------------------
blue                     | Series       | Series[bool]     | 3       | [true, true, false]                              
green                    | Series       | Series[bool]     | 3       | [false, false, true]                             
red                      | Series       | Series[bool]     | 3       | [true, false, true]                              
========================================================================================================================
```
<!-- /example -->

### Example 2

Another delimiter between the items.

<!-- example: kindle/reference/catalog_note/indicate_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({{"text", Stream(pluss::make_note({"red,blue", "blue", "green,red"}))}, {"n", Stream(pluss::make_series({1.0, 1.0, 1.0}))}});
  std::cout << data.keys({"text"}).nt().indicate(",") << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
kindle::Catalog  keys=3
keys: [blue, green, red]
------------------------------------------------------------------------------------------------------------------------
key                      | kind         | dtype            | cs      | preview                                          
------------------------------------------------------------------------------------------------------------------------
blue                     | Series       | Series[bool]     | 3       | [true, true, false]                              
green                    | Series       | Series[bool]     | 3       | [false, false, true]                             
red                      | Series       | Series[bool]     | 3       | [true, false, true]                              
========================================================================================================================
```
<!-- /example -->

### Example 3

A prefix for the new key names.

<!-- example: kindle/reference/catalog_note/indicate_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({{"text", Stream(pluss::make_note({"red|blue", "blue", "green|red"}))}, {"n", Stream(pluss::make_series({1.0, 1.0, 1.0}))}});
  std::cout << data.keys({"text"}).nt().indicate("|", "is_") << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
kindle::Catalog  keys=3
keys: [is_blue, is_green, is_red]
------------------------------------------------------------------------------------------------------------------------
key                      | kind         | dtype            | cs      | preview                                          
------------------------------------------------------------------------------------------------------------------------
is_blue                  | Series       | Series[bool]     | 3       | [true, true, false]                              
is_green                 | Series       | Series[bool]     | 3       | [false, false, true]                             
is_red                   | Series       | Series[bool]     | 3       | [true, false, true]                              
========================================================================================================================
```
<!-- /example -->

### Example 4

The expansions read exactly one key; with two keys selected the call raises.

<!-- example: kindle/reference/catalog_note/indicate_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({{"text", Stream(pluss::make_note({"a-b", "c-d"}))}, {"other", Stream(pluss::make_note({"e-f", "g-h"}))}});
  try {
    std::cout << data.nt().indicate() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "indicate: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
indicate: Catalog::nt().indicate requires one key; select it with keys({"name"}).nt()
```
<!-- /example -->

## See Also

- [`CatalogNoteAccessor`](../../catalog_note_accessor_api_reference)
