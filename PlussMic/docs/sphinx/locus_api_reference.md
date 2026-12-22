<!-- pluss-hand-authored -->

# Locus API Reference

This page documents the public `Locus` surface as part of the `bundle` workspace
model.

`Locus` is a named, heterogeneous workspace of [`Catalog`](catalog_api_reference.md)s
with declared relationships -- the `Catalog` counterpart of
[`Nexus`](nexus_api_reference.md), which coordinates `DataFrame`s. Native Locus joins,
pulls, traversal, plans, and integrity checks preserve Catalog and Stream semantics;
their matching and gathering work runs through the shared relational and Catalog
kernels rather than forcing ragged data through a rectangular frame. `nexus()` remains
the explicit aligned bridge for DataFrame-oriented workflows, reports, and SQL.

Use the `pluss::bundle` namespace for `Locus` itself, and `pluss::kindle` for the
`Catalog` objects it coordinates.

```{note} No dedicated constructor page
Construct a `Locus` with `Locus({{"name", catalog}, ...})` (a vector or brace list of
name/`Catalog` pairs); there is no dedicated constructor page, the same as `Nexus`'s
own constructors. The two named factories, `from_archive` and `from_nexus`, each have
their own page.
```

```{note} Full surface coverage
`Locus` has over a hundred public members across six classes (`Locus`, `LocusPull`,
`LocusPullAgg`, `LocusTraverse`, `LocusQuery`, `LocusQueryPrepared`). Every one has a
method page: the sidebar here covers `Locus` itself; `LocusPull` and
`LocusPullAgg` have their own landing pages
([`LocusPull`](locus_pull_api_reference.md), [`LocusPullAgg`](locus_pull_agg_api_reference.md));
and `LocusTraverse`, `LocusQuery`, and `LocusQueryPrepared` have theirs
([`LocusTraverse`](locus_traverse_api_reference.md), [`LocusQuery`](locus_query_api_reference.md),
[`LocusQueryPrepared`](locus_query_prepared_api_reference.md)).
```

## Using This Reference

- Use the left sidebar to open one method page at a time.
- Each method page contains its own signature, parameter details, notes, and
  examples with their real output.
- This landing page stays intentionally short so the content panel is not one giant
  scroll of every method.

## Method Pages

The sidebar lists methods alphabetically. You can also use the search box to jump
directly to a method name. Every public method has its own page, with its signature, a
description, parameters, the value it returns, the errors it raises and worked
examples with their real output. `from_archive` and `from_nexus` are the two named
ways to start a workspace; `pull`, `from` and `query` open the builders
described below.

```{toctree}
:hidden:
:maxdepth: 1

api/locus/add_relationship
api/locus/apply
api/locus/apply_all
api/locus/audit
api/locus/audit_report
api/locus/cache_stats
api/locus/catalog
api/locus/catalogs
api/locus/check
api/locus/deduce
api/locus/default_policy
api/locus/defined
api/locus/detect_orphans
api/locus/drop
api/locus/dropinf
api/locus/dropinvalid
api/locus/dropnan
api/locus/dropneginf
api/locus/dropnull
api/locus/dropposinf
api/locus/duplicates
api/locus/empty
api/locus/fillinf
api/locus/fillinvalid
api/locus/fillnan
api/locus/fillneginf
api/locus/fillnull
api/locus/fillposinf
api/locus/fingerprint
api/locus/flow
api/locus/from
api/locus/from_archive
api/locus/from_nexus
api/locus/get
api/locus/grain_audit
api/locus/graph
api/locus/has
api/locus/has_meta
api/locus/has_relationship
api/locus/has_store
api/locus/head
api/locus/inject
api/locus/invalid
api/locus/isinf
api/locus/isnan
api/locus/isneginf
api/locus/isnull
api/locus/isposinf
api/locus/join
api/locus/join_detailed
api/locus/keys
api/locus/link
api/locus/links
api/locus/load
api/locus/materialize
api/locus/meta
api/locus/neighbors
api/locus/nexus
api/locus/notinf
api/locus/notnan
api/locus/notnull
api/locus/nrelationships
api/locus/ntables
api/locus/path
api/locus/plan
api/locus/policy
api/locus/profile
api/locus/pull
api/locus/query
api/locus/read
api/locus/relationship
api/locus/relationship_audit
api/locus/relationships
api/locus/rename
api/locus/run
api/locus/save
api/locus/scan
api/locus/schema
api/locus/select
api/locus/shape
api/locus/show
api/locus/store
api/locus/stores
api/locus/summary
api/locus/table_meta
api/locus/tail
api/locus/to_string
api/locus/unique
api/locus/unlink
api/locus/validate
api/locus/validate_keys
api/locus/validate_relationship
api/locus/with
api/locus/with_policy
api/locus/without
```

<div class="pluss-inline-prev-next">
  <a class="next-link" href="api/locus/construction.html">
    <span class="label">Next</span>
    <span class="title">construction</span>
  </a>
</div>
