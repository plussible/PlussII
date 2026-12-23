<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: e0cf5cecdf59 -->

# Catalog::stats

[Back to Catalog API Reference](../../catalog_api_reference)

## Signature

```cpp
pluss::kindle::Catalog pluss::kindle::Catalog::stats(std::string_view field, std::string_view stat_type) const
```

## What It Does

Computes one summary number for a key of text: its mean, shortest or longest length, the number of entries, or the number of distinct words.

## Parameters

| Parameter | Meaning |
|---|---|
| `field` | The key of text. |
| `stat_type` | `mean` (or `avg`), `min`, `max`, `count`, `vocab` (or `vocab_size`). |

## Returns

A new `Catalog` with a `stat` key (the name of the statistic) and a `value` key.

## Errors

Raises `pluss::Error` when the catalog was declared without a value.

## Practical Examples

### Example 1

The mean length of an entry in characters.

<!-- example: kindle/reference/catalog/stats_1.cpp -->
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
  std::cout << data.stats("text", "mean") << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
kindle::Catalog  keys=2
keys: [stat, value]
------------------------------------------------------------------------------------------------------------------------
key                      | kind         | dtype            | cs      | preview                                          
------------------------------------------------------------------------------------------------------------------------
stat                     | Note         | Note             | 1       | [mean]                                           
value                    | Series       | Series[float64]  | 1       | [12.6666666667]                                  
========================================================================================================================
```
<!-- /example -->

### Example 2

`min` and `max` give the shortest and longest entry.

<!-- example: kindle/reference/catalog/stats_2.cpp -->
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
  std::cout << data.stats("text", "min") << "\n";std::cout << data.stats("text", "max") << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
kindle::Catalog  keys=2
keys: [stat, value]
------------------------------------------------------------------------------------------------------------------------
key                      | kind         | dtype            | cs      | preview                                          
------------------------------------------------------------------------------------------------------------------------
stat                     | Note         | Note             | 1       | [min]                                            
value                    | Series       | Series[float64]  | 1       | [11]                                             
========================================================================================================================

========================================================================================================================
kindle::Catalog  keys=2
keys: [stat, value]
------------------------------------------------------------------------------------------------------------------------
key                      | kind         | dtype            | cs      | preview                                          
------------------------------------------------------------------------------------------------------------------------
stat                     | Note         | Note             | 1       | [max]                                            
value                    | Series       | Series[float64]  | 1       | [14]                                             
========================================================================================================================
```
<!-- /example -->

### Example 3

`count` is the number of entries.

<!-- example: kindle/reference/catalog/stats_3.cpp -->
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
  std::cout << data.stats("text", "count") << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
kindle::Catalog  keys=2
keys: [stat, value]
------------------------------------------------------------------------------------------------------------------------
key                      | kind         | dtype            | cs      | preview                                          
------------------------------------------------------------------------------------------------------------------------
stat                     | Note         | Note             | 1       | [count]                                          
value                    | Series       | Series[float64]  | 1       | [3]                                              
========================================================================================================================
```
<!-- /example -->

### Example 4

`vocab` is the number of distinct words over all entries.

<!-- example: kindle/reference/catalog/stats_4.cpp -->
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
  std::cout << data.stats("text", "vocab") << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
kindle::Catalog  keys=2
keys: [stat, value]
------------------------------------------------------------------------------------------------------------------------
key                      | kind         | dtype            | cs      | preview                                          
------------------------------------------------------------------------------------------------------------------------
stat                     | Note         | Note             | 1       | [vocab]                                          
value                    | Series       | Series[float64]  | 1       | [5]                                              
========================================================================================================================
```
<!-- /example -->

### Example 5

`avg` and `vocab_size` are other names for `mean` and `vocab`.

<!-- example: kindle/reference/catalog/stats_5.cpp -->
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
  std::cout << data.stats("text", "avg") << "\n";std::cout << data.stats("text", "vocab_size") << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
kindle::Catalog  keys=2
keys: [stat, value]
------------------------------------------------------------------------------------------------------------------------
key                      | kind         | dtype            | cs      | preview                                          
------------------------------------------------------------------------------------------------------------------------
stat                     | Note         | Note             | 1       | [avg]                                            
value                    | Series       | Series[float64]  | 1       | [12.6666666667]                                  
========================================================================================================================

========================================================================================================================
kindle::Catalog  keys=2
keys: [stat, value]
------------------------------------------------------------------------------------------------------------------------
key                      | kind         | dtype            | cs      | preview                                          
------------------------------------------------------------------------------------------------------------------------
stat                     | Note         | Note             | 1       | [vocab_size]                                     
value                    | Series       | Series[float64]  | 1       | [5]                                              
========================================================================================================================
```
<!-- /example -->

### Example 6

An error: the statistic must be one that is known.

<!-- example: kindle/reference/catalog/stats_6.cpp -->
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
    std::cout << data.stats("text", "median") << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "stats: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
stats: Catalog::stats: unsupported stat_type 'median'
```
<!-- /example -->

### Example 7

An error: the key must exist.

<!-- example: kindle/reference/catalog/stats_7.cpp -->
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
    std::cout << data.stats("zzz", "mean") << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "stats: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
stats: Catalog::stats: unknown key 'zzz'
```
<!-- /example -->

### Example 8

An error: a catalog declared without a value cannot be used.

<!-- example: kindle/reference/catalog/stats_8.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;

int main() {
  Catalog none;
  try {
    std::cout << none.stats("text", "mean") << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "stats: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
stats: Catalog: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`featurize`](featurize.md): the same lengths for each entry
- [`keywords`](keywords.md): the words

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="stamp.html">
    <span class="label">Previous</span>
    <span class="title">stamp</span>
  </a>
  <a class="next-link" href="std.html">
    <span class="label">Next</span>
    <span class="title">std</span>
  </a>
</div>
