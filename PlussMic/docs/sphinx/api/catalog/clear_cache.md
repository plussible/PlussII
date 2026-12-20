<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 2098d6486125 -->

# Catalog::clear_cache

[Back to Catalog API Reference](../../catalog_api_reference)

## Signature

```cpp
static void pluss::kindle::Catalog::clear_cache()
```

## What It Does

Drops the prepared right-hand sides that joins keep for reuse, and resets the counts.

## Parameters

None.

## Returns

Nothing.

## Errors

Never raises.

## Practical Examples

### Example 1

Drop the cache and the counts.

<!-- example: kindle/reference/catalog/clear_cache_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;

int main() {
  Catalog::clear_cache();
  const auto [hits, misses] = Catalog::cache_stats();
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

- [`cache_stats`](cache_stats.md): read the counts
- [`join`](join.md): the call that fills it

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="clean.html">
    <span class="label">Previous</span>
    <span class="title">clean</span>
  </a>
  <a class="next-link" href="clip.html">
    <span class="label">Next</span>
    <span class="title">clip</span>
  </a>
</div>
