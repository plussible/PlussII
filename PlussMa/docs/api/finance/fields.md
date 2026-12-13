<!-- generated from fields.md.in by PlussMa/docs/tools/render_guide.py; edit the template -->

# Several assets

A `module::Fields` coordinates several single-asset [`Field`](field/Field.md)s, each with its own market, model and engine, and runs one operation across all of them. It is to `Field` what a table collection is to a table: it adds the names and the batching, and leaves every pricing question to the `Field`. Assets that can share a call are merged into one vectorised call; the others are priced one by one. [`Fields::Result`](fields/Result.md) returns a result per asset and the prices laid end to end.

| You want | Use |
|---|---|
| To put assets together | [`Fields::add`](fields/Fields/add.md), [`at`](fields/Fields/at.md), [`contains`](fields/Fields/contains.md) |
| Prices and Greeks of every asset | [`Fields::price`](fields/Fields/price.md) |
| The implied-volatility smile of every asset | [`Fields::implied_vol`](fields/Fields/implied_vol.md) |
| Correlated paths of all assets, for basket and spread payoffs | [`Fields::simulate_paths`](fields/Fields/simulate_paths.md), [`Fields::Paths`](fields/Paths.md) |
| To know how much batching applies | [`Fields::batches`](fields/Fields/batches.md) |
| To check all assets at once | [`Fields::validate`](fields/Fields/validate.md) |

## The Surface

| Symbol | What it is |
|---|---|
| [`Fields`](fields/Fields.md) | Named single-asset Fields priced together, with assets that can share a call merged into one vectorised call. |
| [`Fields::Paths`](fields/Paths.md) | The simulated paths of all assets of a Fields collection, with the asset axis last. |
| [`Fields::Result`](fields/Result.md) | The result of pricing a Fields collection: a Field::Result per asset and every price laid end to end. |

## Assets with your own model

An asset is a `Field`, so it can carry a [`CustomModel`](field/CustomModel.md) in its `custom` member.

| Method | What happens to a custom asset |
|---|---|
| [`add`](fields/Fields/add.md) | added like any other |
| [`price`](fields/Fields/price.md) | priced on its own call; calls run on several threads, so the simulator may run concurrently |
| [`implied_vol`](fields/Fields/implied_vol.md) | taken from its own Monte Carlo prices |
| [`batches`](fields/Fields/batches.md) | counts as one call |
| [`validate`](fields/Fields/validate.md) | its own `validate` is run |
| [`simulate_paths`](fields/Fields/simulate_paths.md) | refused: simulate the asset alone |

<!-- apiref:toctree:start -->
```{toctree}
:maxdepth: 2
:hidden:

fields/Fields
```
<!-- apiref:toctree:end -->
