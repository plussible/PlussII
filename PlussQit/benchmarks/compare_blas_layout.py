"""Match the Series layout probe, including logical integer-valued inputs."""
import statistics
import time
import torch

print(torch.__version__, torch.__config__.show())
i = torch.arange(256)[:, None]
for threads in (1, 2):
    torch.set_num_threads(threads)
    for dtype in (torch.float64, torch.float32):
        x = ((5*i + 3*i.T) % 11 - 5).to(dtype)
        for mode in range(4):
            a, b = [x.T.contiguous().T if mode & bit else x.clone() for bit in (1, 2)]
            samples = []
            for _ in range(25):
                start = time.perf_counter_ns()
                out = a @ b
                samples.append((time.perf_counter_ns() - start)/1000)
            print(f"threads={threads} bits={x.element_size()*8} mode={mode} us={statistics.median(samples[4:])}")
for dtype in (torch.complex64, torch.complex128):
    x = torch.tensor([1+2j, -3+4j], dtype=dtype)
    for op in ("amin", "amax", "relu", "softmax", "log_softmax"):
        try:
            print(dtype, op, getattr(torch, op)(x, **({"dim": 0} if "softmax" in op else {})))
        except RuntimeError as err:
            print(dtype, op, str(err).splitlines()[0])
