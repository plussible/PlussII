# Registry::audit_keys

[Back to Registry API Reference](../../registry_api_reference)

## Signature

```cpp
pluss::kindle::CatalogKeyAudit Registry::audit_keys(const Registry& other, const std::vector<std::string>& left_keys, const std::vector<std::string>& right_keys, const pluss::mic::Policy::Ragged& ragged = pluss::mic::Policy::Ragged::defaults(pluss::mic::Policy::Operation::Relational))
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

**ragged**

Parameter used by this overload. The examples below show the supported call shapes and how the argument changes behavior.

## Returns

`pluss::kindle::CatalogKeyAudit`
    Value produced by this call.

## Examples

Example 1. Pass several names together from a standard string container.

```cpp
auto rg = pluss::scribble::Registry({
    {"ids", pluss::scribble::Slot({pluss::make_series(1), pluss::make_series(2), pluss::make_series(3)})},
    {"city", pluss::scribble::Slot({pluss::make_note("Accra"), pluss::make_note("Tema"), pluss::make_note("Kumasi")})},
});

auto out = rg.audit_keys();
```

### Output

```text
The call completes and returns the contract described under Output.
```


<div class="pluss-inline-prev-next">
  <a class="prev-link" href="astype.html">
    <span class="label">Previous</span>
    <span class="title">astype</span>
  </a>
  <a class="next-link" href="begin.html">
    <span class="label">Next</span>
    <span class="title">begin</span>
  </a>
</div>
