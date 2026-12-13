# Registry::match_keys

[Back to Registry API Reference](../../registry_api_reference)

## Signature

```cpp
pluss::kindle::CatalogMatch Registry::match_keys(const Registry& other, const std::vector<std::string>& left_keys, const std::vector<std::string>& right_keys, pluss::relational::JoinHow how, std::optional<pluss::relational::RelationshipCardinality> validate = std::nullopt, const pluss::mic::Policy::Ragged& ragged = pluss::mic::Policy::Ragged::defaults(pluss::mic::Policy::Operation::Relational))
```

## What It Does

Uses the public contract shown above to inspect, transform, summarize, or combine the current object without changing the rest of its alignment model unexpectedly.

## Parameters

**other**

Second frame, shelf, or scalar operand supplied for binary combination, comparison, alignment, or join-style work.

**left_keys**

Parameter used by this overload. The examples below show the supported call shapes and how the argument changes behavior.

**right_keys**

Parameter used by this overload. The examples below show the supported call shapes and how the argument changes behavior.

**how**

Join mode for `DataFrame::unify(...)`.

Supported values:
- `common`: Keep only rows whose key values match on both sides.
- `keep_left`: Preserve left keys and attach right-hand matches where they exist.
- `keep_right`: Preserve right keys and attach left-hand matches where they exist.
- `unite`: Keep the stable union of keys from both frames.
- `cross`: Create the cartesian product; key feature arguments must be empty.
- `left_only`: Keep left rows whose keys do not occur on the right.
- `right_only`: Keep right rows whose keys do not occur on the left.

**validate**

Optional key-cardinality check for `DataFrame::unify(...)`.

Supported values:
- `many_to_many`: Allow duplicate key values on both sides. This is the default.
- `one_to_one`: Require each key to appear at most once on both sides.
- `one_to_many`: Require unique keys on the left and allow duplicates on the right.
- `many_to_one`: Allow duplicates on the left and require unique keys on the right.

**ragged**

Parameter used by this overload. The examples below show the supported call shapes and how the argument changes behavior.

## Returns

`pluss::kindle::CatalogMatch`
    Value produced by this call.

## Examples

Example 1. Pass several names together from a standard string container.

```cpp
auto rg = pluss::scribble::Registry({
    {"ids", pluss::scribble::Slot({pluss::make_series(1), pluss::make_series(2), pluss::make_series(3)})},
    {"city", pluss::scribble::Slot({pluss::make_note("Accra"), pluss::make_note("Tema"), pluss::make_note("Kumasi")})},
});

auto out = rg.match_keys();
```

### Output

```text
The call completes and returns the contract described under Output.
```


<div class="pluss-inline-prev-next">
  <a class="prev-link" href="match.html">
    <span class="label">Previous</span>
    <span class="title">match</span>
  </a>
  <a class="next-link" href="matmul.html">
    <span class="label">Next</span>
    <span class="title">matmul</span>
  </a>
</div>
