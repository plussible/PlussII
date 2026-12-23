# `pluss::ai::nn::parallel`

Data-parallel training on one machine. Several replicas of a model each take a shard of every batch, their gradients are combined, and one optimizer step on the primary model keeps all replicas identical. The replicas are ordinary models built by the caller; nothing here builds or copies a model's structure.

## The Surface

| Entity | What it gives you |
|---|---|
| [`DataParallel`](parallel/DataParallel.md) | the step: shards, one replica per shard in parallel, combine, one optimizer step, copy back |
| [`DataParallel::step`](parallel/DataParallel/step.md) | runs one training step on a batch |
| [`DataParallel::sync`](parallel/DataParallel/sync.md) | copies the primary into the replicas |
| [`DataParallel::size`](parallel/DataParallel/size.md) | the number of replicas |
| [`DataParallel::primary`](parallel/DataParallel/primary.md) | the model the optimizer works on |
| [`DataParallelOptions`](parallel/DataParallelOptions.md) | buffers, loss reduction, worker count |
| [`split`](parallel/split.md) | cuts a batch into shards |
| [`average`](parallel/average.md) | the weighted mean of the replicas' gradients |
| [`total`](parallel/total.md) | the sum of the replicas' gradients |

## What Is Supported

- Replicas on one platform and in one type; a replica on another platform is an error, and no gradient goes through the host.
- A loss that is a mean (`Mean`) or a sum (`Sum`) over the rows of a shard; shards of different sizes are weighted correctly.
- Any optimizer: it receives the combined gradient through `Optimizer::step(gradients)`, so clipping applies to the combined gradient.
- Models with running statistics, with a stated difference: see [`DataParallelOptions`](parallel/DataParallelOptions.md).

Checked on the CPU. Replicas on a GPU platform pass the same checks, but the step has not been run there yet.

Not supported: more than one GPU, and more than one machine.

```{toctree}
:maxdepth: 2
:hidden:

parallel/DataParallel
parallel/DataParallel/step
parallel/DataParallel/sync
parallel/DataParallel/size
parallel/DataParallel/primary
parallel/DataParallelOptions
parallel/split
parallel/average
parallel/total
```
