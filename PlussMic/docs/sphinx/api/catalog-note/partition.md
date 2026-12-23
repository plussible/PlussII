<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 2911877edeea -->

# CatalogNoteAccessor::partition

[Back to CatalogNoteAccessor API Reference](../../catalog_note_accessor_api_reference)

## Signature

```cpp
pluss::kindle::Catalog pluss::kindle::CatalogNoteAccessor::partition(std::string_view separator, std::string prefix = "part") const
```

## What It Does

Cuts the text of each key at the first separator and returns three new keys: what comes before it, the separator itself and what comes after it. A text without the separator keeps all of it under the first key and leaves the other two empty. Use `split` to cut at every separator.

## Parameters

| Parameter | Meaning |
|---|---|
| `separator` | The text to cut at. |
| `prefix` | The start of the new key names; an underscore and the index of the part follow. Default `part`, giving `part_0`, `part_1`, `part_2`. |

## Returns

A `Catalog`

## Errors

Raises `pluss::Error` when the catalog selects other than one key or the key does not hold text, and when the key was declared without a value.

## Practical Examples

### Example 1

Splits each text at the first separator.

<!-- example: kindle/reference/catalog_note/partition_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({{"text", Stream(pluss::make_note({"a-b-c", "d-e", "f"}))}, {"n", Stream(pluss::make_series({1.0, 1.0, 1.0}))}});
  std::cout << data.keys({"text"}).nt().partition("-") << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
kindle::Catalog  keys=3
keys: [part_0, part_1, part_2]
------------------------------------------------------------------------------------------------------------------------
key                      | kind         | dtype            | cs      | preview                                          
------------------------------------------------------------------------------------------------------------------------
part_0                   | Note         | Note             | 3       | [a, d, f]                                        
part_1                   | Note         | Note             | 3       | [-, -, ]                                         
part_2                   | Note         | Note             | 3       | [b-c, e, ]                                       
========================================================================================================================
```
<!-- /example -->

### Example 2

Names the new keys with another prefix.

<!-- example: kindle/reference/catalog_note/partition_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({{"text", Stream(pluss::make_note({"a-b-c", "d-e", "f"}))}, {"n", Stream(pluss::make_series({1.0, 1.0, 1.0}))}});
  std::cout << data.keys({"text"}).nt().partition("-", "piece") << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
kindle::Catalog  keys=3
keys: [piece_0, piece_1, piece_2]
------------------------------------------------------------------------------------------------------------------------
key                      | kind         | dtype            | cs      | preview                                          
------------------------------------------------------------------------------------------------------------------------
piece_0                  | Note         | Note             | 3       | [a, d, f]                                        
piece_1                  | Note         | Note             | 3       | [-, -, ]                                         
piece_2                  | Note         | Note             | 3       | [b-c, e, ]                                       
========================================================================================================================
```
<!-- /example -->

### Example 3

A text without the separator keeps all of it in the first piece.

<!-- example: kindle/reference/catalog_note/partition_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({{"text", Stream(pluss::make_note({"abc", "def"}))}, {"n", Stream(pluss::make_series({1.0, 1.0}))}});
  std::cout << data.keys({"text"}).nt().partition("-") << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
kindle::Catalog  keys=3
keys: [part_0, part_1, part_2]
------------------------------------------------------------------------------------------------------------------------
key                      | kind         | dtype            | cs      | preview                                          
------------------------------------------------------------------------------------------------------------------------
part_0                   | Note         | Note             | 2       | [abc, def]                                       
part_1                   | Note         | Note             | 2       | [, ]                                             
part_2                   | Note         | Note             | 2       | [, ]                                             
========================================================================================================================
```
<!-- /example -->

### Example 4

The expansions read exactly one key; with two keys selected the call raises.

<!-- example: kindle/reference/catalog_note/partition_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({{"text", Stream(pluss::make_note({"a-b", "c-d"}))}, {"other", Stream(pluss::make_note({"e-f", "g-h"}))}});
  try {
    std::cout << data.nt().partition("-") << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "partition: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
partition: Catalog::nt().partition requires one key; select it with keys({"name"}).nt()
```
<!-- /example -->

## See Also

- [`CatalogNoteAccessor`](../../catalog_note_accessor_api_reference)
