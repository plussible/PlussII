<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 5976cdf5ed32 -->

# CatalogNoteAccessor::split

[Back to CatalogNoteAccessor API Reference](../../catalog_note_accessor_api_reference)

## Signature

```cpp
pluss::kindle::Catalog pluss::kindle::CatalogNoteAccessor::split(std::string_view delimiter, std::int64_t limit = -1, std::string prefix = "part") const
pluss::kindle::Catalog pluss::kindle::CatalogNoteAccessor::split(std::string_view pattern, const pluss::table::TextOptions& options) const
```

## What It Does

Cuts the text of each key at a delimiter, or at a pattern, and returns the pieces as new keys in a catalog: the first piece of every text under the first key, the second under the next, and so on. Use `partition` for a cut at the first separator only.

## Parameters

| Parameter | Meaning |
|---|---|
| `delimiter` | The text to cut at. |
| `limit` | The most cuts for each text; the rest of the text stays in the last piece. `-1` (default) cuts at every delimiter. |
| `prefix` | The start of the new key names; an underscore and the index of the piece follow. Default `part`, giving `part_0`, `part_1`, .... |
| `pattern`, `options` | A pattern to cut at, with a `TextOptions`: `regex` reads the pattern as a regular expression (default false, plain text), `case_sensitive` (default true), `limit` and `prefix` as above. |

## Returns

A `Catalog`

## Errors

Raises `pluss::Error` when the catalog selects other than one key or the key does not hold text, and when the key was declared without a value.

## Practical Examples

### Example 1

Cuts every text at each delimiter.

<!-- example: kindle/reference/catalog_note/split_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({{"text", Stream(pluss::make_note({"a-b-c", "d-e", "f"}))}, {"n", Stream(pluss::make_series({1.0, 1.0, 1.0}))}});
  std::cout << data.keys({"text"}).nt().split("-") << "\n";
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
part_1                   | Note         | Note             | 3       | [b, e, NULL]                                     
part_2                   | Note         | Note             | 3       | [c, NULL, NULL]                                  
========================================================================================================================
```
<!-- /example -->

### Example 2

Limits the number of cuts; the rest of the text stays in the last piece.

<!-- example: kindle/reference/catalog_note/split_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({{"text", Stream(pluss::make_note({"a-b-c", "d-e", "f"}))}, {"n", Stream(pluss::make_series({1.0, 1.0, 1.0}))}});
  std::cout << data.keys({"text"}).nt().split("-", 1) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
kindle::Catalog  keys=2
keys: [part_0, part_1]
------------------------------------------------------------------------------------------------------------------------
key                      | kind         | dtype            | cs      | preview                                          
------------------------------------------------------------------------------------------------------------------------
part_0                   | Note         | Note             | 3       | [a, d, f]                                        
part_1                   | Note         | Note             | 3       | [b-c, e, NULL]                                   
========================================================================================================================
```
<!-- /example -->

### Example 3

Names the new keys with another prefix.

<!-- example: kindle/reference/catalog_note/split_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({{"text", Stream(pluss::make_note({"a-b-c", "d-e", "f"}))}, {"n", Stream(pluss::make_series({1.0, 1.0, 1.0}))}});
  std::cout << data.keys({"text"}).nt().split("-", -1, "piece") << "\n";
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
piece_1                  | Note         | Note             | 3       | [b, e, NULL]                                     
piece_2                  | Note         | Note             | 3       | [c, NULL, NULL]                                  
========================================================================================================================
```
<!-- /example -->

### Example 4

Cuts at a pattern: `regex` reads the first argument as a regular expression and `prefix` names the keys.

<!-- example: kindle/reference/catalog_note/split_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({{"text", Stream(pluss::make_note({"a-b;c", "d;e", "f"}))}, {"n", Stream(pluss::make_series({1.0, 1.0, 1.0}))}});
  std::cout << data.keys({"text"}).nt().split("[-;]", {.regex = true, .prefix = "p"}) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
kindle::Catalog  keys=3
keys: [p_0, p_1, p_2]
------------------------------------------------------------------------------------------------------------------------
key                      | kind         | dtype            | cs      | preview                                          
------------------------------------------------------------------------------------------------------------------------
p_0                      | Note         | Note             | 3       | [a, d, f]                                        
p_1                      | Note         | Note             | 3       | [b, e, NULL]                                     
p_2                      | Note         | Note             | 3       | [c, NULL, NULL]                                  
========================================================================================================================
```
<!-- /example -->

### Example 5

Cuts at a pattern without regard to case.

<!-- example: kindle/reference/catalog_note/split_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({{"text", Stream(pluss::make_note({"aXbxc", "dXe"}))}, {"n", Stream(pluss::make_series({1.0, 1.0}))}});
  std::cout << data.keys({"text"}).nt().split("x", {.regex = true, .case_sensitive = false}) << "\n";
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
part_0                   | Note         | Note             | 2       | [a, d]                                           
part_1                   | Note         | Note             | 2       | [b, e]                                           
part_2                   | Note         | Note             | 2       | [c, NULL]                                        
========================================================================================================================
```
<!-- /example -->

### Example 6

The expansions read exactly one key; with two keys selected the call raises.

<!-- example: kindle/reference/catalog_note/split_6.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({{"text", Stream(pluss::make_note({"a-b", "c-d"}))}, {"other", Stream(pluss::make_note({"e-f", "g-h"}))}});
  try {
    std::cout << data.nt().split("-") << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "split: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
split: Catalog::nt().split requires one key; select it with keys({"name"}).nt()
```
<!-- /example -->

## See Also

- [`CatalogNoteAccessor`](../../catalog_note_accessor_api_reference)
