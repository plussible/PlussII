<!-- pluss-hand-authored -->

# CUDA Devices API Reference

[Back to PlussQit API Reference](../api_reference.md)

A machine can have several GPUs. This reference covers the functions in `pluss::cuda` that ask which devices exist, choose the one a thread computes on, and combine values across devices, together with [`Series::device_index`](api/series/device_index.md) and the device form of [`Series::to`](api/series/to.md).

## How devices work

Every thread has a current device, 0 until it is changed. A new Series is allocated on the current device and remembers it; a kernel runs on the current device. An operation given a Series of another device than the current one raises `pluss::Error`: work on a device runs inside a [`DeviceGuard`](api/cuda/DeviceGuard.md) for it, and a Series reaches another device only through `to(pluss::pCUDA, device)`. Nothing is copied between devices on its own, and nothing is copied through the host: a copy needs a direct link ([`peer_access`](api/cuda/peer_access.md)) and is an error without one.

Code that never names a device behaves as before: one device, number 0.

## Functions

**Table 1. The functions of `pluss::cuda` for several devices**

| Function | Purpose |
|---|---|
| [`device_count`](api/cuda/device_count.md) | How many devices the machine has. |
| [`current_device`](api/cuda/current_device.md) | The device this thread computes on. |
| [`set_device`](api/cuda/set_device.md) | Change this thread's device. |
| [`DeviceGuard`](api/cuda/DeviceGuard.md) | Change it for a scope and restore it. |
| [`device_name`](api/cuda/device_name.md) | The name of a device. |
| [`peer_access`](api/cuda/peer_access.md) | Whether one device reads another's memory directly. |
| [`free_memory`](api/cuda/free_memory.md) | Bytes of a device nobody is using. |
| [`total_memory`](api/cuda/total_memory.md) | Bytes of memory a device has. |
| [`speed`](api/cuda/speed.md) | How fast a device multiplies matrices, measured once. |
| [`best_devices`](api/cuda/best_devices.md) | The best free devices to train on, best first. |
| [`all_reduce`](api/cuda/all_reduce.md) | The sum of one Series per device, left on every device. |
| [`collective_available`](api/cuda/collective_available.md) | Whether `all_reduce` can run on this machine. |
| [`collective_error`](api/cuda/collective_error.md) | Why it cannot. |

```{toctree}
:hidden:
:maxdepth: 1

api/cuda/device_count
api/cuda/current_device
api/cuda/set_device
api/cuda/device_name
api/cuda/peer_access
api/cuda/DeviceGuard
api/cuda/collective_available
api/cuda/collective_error
api/cuda/free_memory
api/cuda/total_memory
api/cuda/speed
api/cuda/best_devices
api/cuda/all_reduce
```
