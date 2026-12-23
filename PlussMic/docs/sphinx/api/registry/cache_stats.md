<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: e0aa03f65177 -->

# Registry::cache_stats

[Back to Registry API Reference](../../registry_api_reference)

## Signature

```cpp
static std::pair<std::int64_t, std::int64_t> pluss::scribble::Registry::cache_stats()
```

## What It Does

Gives the number of times a join reused a prepared right-hand side (hits) and built one (misses) since the program started or the cache was cleared. A join caches only for large non-text tracks, so small joins do not change the counts.

## Parameters

None.

## Returns

A pair: hits, then misses.

## Errors

Never raises.

## Practical Examples

### Example 1

Joins on large non-text tracks reuse the prepared right side; this counts hits and misses since the program started.

<!-- example: scribble/reference/registry/cache_stats_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto people = Registry({
      {"id", Slot(pluss::make_series({1.0, 2.0, 3.0, 4.0}))},
      {"city", Slot(pluss::make_note({"Accra", "Tema", "Ho", "Wa"}))},
  });
  const auto scores = Registry({
      {"id", Slot(pluss::make_series({2.0, 3.0, 5.0}))},
      {"score", Slot(pluss::make_series({20.0, 30.0, 50.0}))},
  });
  pluss::kindle::CatalogJoinSpec spec;
  spec.left_keys = {"id"};
  spec.right_keys = {"id"};
  const auto joined = people.join(scores, spec);
  const auto [hits, misses] = Registry::cache_stats();
  std::cout << hits << " " << misses << "\n";
  return 0;
}
```

Output

```text
0 0
```
<!-- /example -->

## See Also

- [`clear_cache`](clear_cache.md): drop the cache
- [`join`](join.md): the call that uses it

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="bucketize.html">
    <span class="label">Previous</span>
    <span class="title">bucketize</span>
  </a>
  <a class="next-link" href="cast.html">
    <span class="label">Next</span>
    <span class="title">cast</span>
  </a>
</div>
