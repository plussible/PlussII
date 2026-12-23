<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 26b0360b1cc8 -->

# DataFrame::radd

[Back to DataFrame API Reference](../../dataframe_api_reference)

## Signature

```cpp
DataFrame DataFrame::radd(double other) const
```

## What It Does

The reflected (right-hand) form of [`add()`](add.md): computes `other + frame` instead
of `frame + other`. `radd()`, [`rsub()`](rsub.md), `rmul`, `rdiv`, `rtruediv`,
`rfloordiv`, `rmod`, and `rpow` are the reflected counterparts of the eight forward
arithmetic methods, all scalar-only (`double other`) — there is no reflected
`DataFrame`-to-`DataFrame` or `Shelf` form, since swapping which side is the "frame"
is unambiguous once a scalar is the other operand.

For addition specifically, `frame.add(other)` and `frame.radd(other)` produce the
*same* result, since addition is commutative — `radd()` mainly exists for symmetry
with the rest of the reflected family (where operand order genuinely changes the
result, such as [`rsub()`](rsub.md)) and for call sites where "the scalar comes first"
reads more naturally.

- All eight reflected methods (`radd`, `rsub`, `rmul`, `rdiv`, `rtruediv`,
  `rfloordiv`, `rmod`, `rpow`) only accept a scalar `double`; there is no reflected
  `DataFrame` or `Shelf` overload.
- For commutative operations (`radd`, `rmul`), the reflected and forward forms always
  agree. For non-commutative operations (`rsub`, `rdiv`, `rtruediv`, `rfloordiv`,
  `rmod`, `rpow`), the reflected form computes a genuinely different result — see
  [`rsub()`](rsub.md) for a worked example.

## Parameters

**other** (`double`)

The scalar added to every numeric feature on the frame.

## Returns

`DataFrame`
    A new frame, same shape as the source, with every numeric feature increased by
    `other`. Non-numeric features are left unchanged.

## Errors

Raises `pluss::Error` when the frame was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

`radd()` and `add()` produce the same result for addition.

<!-- example: table/reference/dataframe/radd_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto values = DataFrame({
      {"x", pluss::make_series({2.0, 3.0, 4.0})},
  }, pluss::make_note({"a", "b", "c"}));

  auto out = values.radd(10.0);
  std::cout << out; std::cout << "\n";
  return 0;
}
```

Output

```text
===========
     | x   
-----------
a    | 12  
b    | 13  
c    | 14  
-----------
[3 cs x 1 feat]
```
<!-- /example -->

### Example 2

The scalar goes on the left, so each value `a` becomes `10.0 + a`; a second scalar shows the same rule.

<!-- example: table/reference/dataframe/radd_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto frame = DataFrame({
      {"a", Shelf(pluss::make_series({1.0, 4.0, 9.0}))},
      {"b", Shelf(pluss::make_series({2.0, 3.0, 5.0}))},
  });
  std::cout << frame << "\n";
  std::cout << frame.radd(10.0) << "\n";
  std::cout << frame.radd(2.0) << "\n";
  return 0;
}
```

Output

```text
=================
     | a     b   
-----------------
0    | 1     2   
1    | 4     3   
2    | 9     5   
-----------------
[3 cs x 2 feat]
=================
     | a     b   
-----------------
0    | 11    12  
1    | 14    13  
2    | 19    15  
-----------------
[3 cs x 2 feat]
=================
     | a     b   
-----------------
0    | 3     4   
1    | 6     5   
2    | 11    7   
-----------------
[3 cs x 2 feat]
```
<!-- /example -->

### Example 3

An error: a frame without a value cannot be used.

<!-- example: table/reference/dataframe/radd_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto values = DataFrame({
      {"x", pluss::make_series({2.0, 3.0, 4.0})},
  }, pluss::make_note({"a", "b", "c"}));
  DataFrame bad;
  try {
    auto out = bad.radd(10.0);
  } catch (const pluss::Error& e) {
    std::cout << "radd: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
radd: DataFrame: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`DataFrame::add`](add.md): the forward form, and the full explanation of this
  arithmetic family's shared behavior.
- [`DataFrame::rsub`](rsub.md): the reflected subtraction, where operand order
  actually changes the result.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="query.html">
    <span class="label">Previous</span>
    <span class="title">query</span>
  </a>
  <a class="next-link" href="rand.html">
    <span class="label">Next</span>
    <span class="title">rand</span>
  </a>
</div>

