<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 99d8fd4f6405 -->

# Catalog::rank

[Back to Catalog API Reference](../../catalog_api_reference)

## Signature

```cpp
pluss::kindle::Catalog pluss::kindle::Catalog::rank(pluss::table::RankTieRule ties = pluss::table::RankTieRule::Average, pluss::table::RankNullRule nulls = pluss::table::RankNullRule::Keep, bool ascending = true, bool percentage = false) const
```

## What It Does

Replaces the numbers of every key by their place in sorted order, starting at 1. Each key is ranked on its own; keys that are not numbers are left as they are.

## Parameters

| Parameter | Meaning |
|---|---|
| `ties` | What equal values get: `Average` (default), `Lowest`, `Highest`, `First` or `Dense`. |
| `nulls` | Where missing values go: `Keep` (default) leaves them missing, `Top` ranks them first, `Bottom` last. |
| `ascending` | True (default) gives place 1 to the smallest. |
| `percentage` | True divides the places by the number ranked. |

## Returns

A new `Catalog`. The original is unchanged.

## Errors

Raises `pluss::Error` when the catalog was declared without a value.

## Practical Examples

Every overload and option below appears in at least one example:

- Every tie rule
- Every null rule
- Descending and percentage
- Keys that are not numbers
- An undefined catalog

### Example 1

Rows ranked within each key, ties sharing the mean place.

<!-- example: kindle/reference/catalog/rank_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"score", Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}))},
      {"visits", Stream(pluss::make_series({10.0, 20.0, 30.0, 40.0, 50.0}))},
  });
  std::cout << data.rank() << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
kindle::Catalog  keys=2
keys: [score, visits]
------------------------------------------------------------------------------------------------------------------------
key                      | kind         | dtype            | cs      | preview                                          
------------------------------------------------------------------------------------------------------------------------
score                    | Series       | Series[float64]  | 5       | [3, 1.5, 4, ..., 5]                              
visits                   | Series       | Series[float64]  | 5       | [1, 2, 3, ..., 5]                                
========================================================================================================================
```
<!-- /example -->

### Example 2

Every way of ranking ties.

<!-- example: kindle/reference/catalog/rank_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"city", Stream(pluss::make_note({"Accra", "Tema", "Kumasi", "Ho", "Wa"}))},
      {"score", Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}))},
      {"visits", Stream(pluss::make_series({10.0, 20.0, 30.0, 40.0, 50.0}))},
  });
  for (auto ties : {pluss::table::RankTieRule::Average, pluss::table::RankTieRule::Lowest, pluss::table::RankTieRule::Highest, pluss::table::RankTieRule::First, pluss::table::RankTieRule::Dense}) {
    std::cout << data.rank(ties).keys("score") << "\n";
  }
  return 0;
}
```

Output

```text
0  3
1  1.5
2  4
3  1.5
4  5
Name: score, ptype: Series

0  3
1  1
2  4
3  1
4  5
Name: score, ptype: Series

0  3
1  2
2  4
3  2
4  5
Name: score, ptype: Series

0  3
1  1
2  4
3  2
4  5
Name: score, ptype: Series

0  2
1  1
2  3
3  1
4  4
Name: score, ptype: Series
```
<!-- /example -->

### Example 3

Largest first, and as a share of the number ranked.

<!-- example: kindle/reference/catalog/rank_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"score", Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}))},
      {"visits", Stream(pluss::make_series({10.0, 20.0, 30.0, 40.0, 50.0}))},
  });
  std::cout << data.rank(pluss::table::RankTieRule::Average, pluss::table::RankNullRule::Keep, false, true) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
kindle::Catalog  keys=2
keys: [score, visits]
------------------------------------------------------------------------------------------------------------------------
key                      | kind         | dtype            | cs      | preview                                          
------------------------------------------------------------------------------------------------------------------------
score                    | Series       | Series[float64]  | 5       | [0.6, 0.9, 0.4, ..., 0.2]                        
visits                   | Series       | Series[float64]  | 5       | [1, 0.8, 0.6, ..., 0.2]                          
========================================================================================================================
```
<!-- /example -->

### Example 4

Missing values: kept missing, ranked first or last.

<!-- example: kindle/reference/catalog/rank_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"score", Stream(pluss::make_series({3.0, 1.0, 4.0, 2.0}), pluss::make_series({true, false, true, true}))},
      {"visits", Stream(pluss::make_series({10.0, 20.0, 30.0, 40.0}))},
  });
  for (auto nulls : {pluss::table::RankNullRule::Keep, pluss::table::RankNullRule::Top, pluss::table::RankNullRule::Bottom}) {
    std::cout << data.rank(pluss::table::RankTieRule::Average, nulls).keys("score") << "\n";
  }
  return 0;
}
```

Output

```text
0  2
1  NULL
2  3
3  1
Name: score, ptype: Series

0  3
1  1
2  4
3  2
Name: score, ptype: Series

0  2
1  4
2  3
3  1
Name: score, ptype: Series
```
<!-- /example -->

### Example 5

Keys that are not numbers pass through unchanged.

<!-- example: kindle/reference/catalog/rank_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"city", Stream(pluss::make_note({"Accra", "Tema", "Kumasi", "Ho", "Wa"}))},
      {"score", Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}))},
      {"visits", Stream(pluss::make_series({10.0, 20.0, 30.0, 40.0, 50.0}))},
  });
  std::cout << data.rank() << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
kindle::Catalog  keys=3
keys: [city, score, visits]
------------------------------------------------------------------------------------------------------------------------
key                      | kind         | dtype            | cs      | preview                                          
------------------------------------------------------------------------------------------------------------------------
city                     | Note         | Note             | 5       | [Accra, Tema, Kumasi, ..., Wa]                   
score                    | Series       | Series[float64]  | 5       | [3, 1.5, 4, ..., 5]                              
visits                   | Series       | Series[float64]  | 5       | [1, 2, 3, ..., 5]                                
========================================================================================================================
```
<!-- /example -->

### Example 6

An error: a catalog declared without a value cannot be used.

<!-- example: kindle/reference/catalog/rank_6.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;

int main() {
  const Catalog data;
  try {
    std::cout << data.rank() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "rank: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
rank: Catalog: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`sort`](sort.md): order the rows
- [`shift`](shift.md): move the values

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="rand.html">
    <span class="label">Previous</span>
    <span class="title">rand</span>
  </a>
  <a class="next-link" href="rdiv.html">
    <span class="label">Next</span>
    <span class="title">rdiv</span>
  </a>
</div>
