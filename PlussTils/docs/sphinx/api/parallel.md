# Parallel API Reference

[Back to PlussTils API Reference](../api_reference.md) · [Parallel guide](../manual/tils-parallel.md)

Run independent work on all the cores: a parallel loop, a parallel map, and tasks in the background. Everything is in
`pluss::tils`, from `<pluss/tils/kit/parallel.h>` or `<pluss/tils.h>`. Each page below has its signature, its behaviour
and complete programs with their output. The [guide](../manual/tils-parallel.md) walks from a plain loop to full case
studies.

## Loops

| Operation | Choose it when | Page |
|---|---|---|
| `parfor` | the same work runs over indices or data, with or without a result | [parfor](parallel-parfor.md) |
| `parmap` | a result is required, and the compiler should check it | [parmap](parallel-parmap.md) |

| Loop option | What it controls | Page |
|---|---|---|
| `workers` | how many threads one loop may use | [workers](parallel-workers.md) |
| `chunk` | how many iterations a thread takes at a time | [chunk](parallel-chunk.md) |
| `seed` | the random numbers of each iteration | [seed](parallel-seed.md) |

## Tasks

| Operation | What it does | Page |
|---|---|---|
| `spawn` | starts one job in the background | [spawn](parallel-spawn.md) |
| `Future<T>` | the value a job will produce | [Future](parallel-future.md) |
| `wait` | waits for several jobs | [wait](parallel-wait.md) |
| `next` | hands back jobs as they finish | [next](parallel-next.md) |
| `threads` | reads or sets the number of threads | [threads](parallel-threads.md) |

A loop runs over indices (`std::int64_t`, half-open ranges), a `Series`, a `Note` or a vector, and returns what its
body returns. Errors, whether from a bad argument or from your own code
running in parallel, arrive as `pluss::Error`.

```{toctree}
:maxdepth: 2
:hidden:

parallel-parfor
parallel-parmap
parallel-workers
parallel-chunk
parallel-seed
parallel-spawn
parallel-future
parallel-wait
parallel-next
parallel-threads
```
