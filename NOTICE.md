# NOTICE

PlussII is open source software distributed under the BSD 3-Clause License.
See `LICENSE` for the license terms.

Copyright (c) 2026 plussible.

## Third-party components in the release archives

The release archives link the following libraries statically so that Excel and
Parquet loading and saving work without installing anything. Each keeps its own
license, and you must comply with it when you redistribute the archives.

| Library | Used for | License |
| --- | --- | --- |
| Apache Arrow and Apache Parquet (C++) | Parquet reading and writing | Apache License 2.0 |
| Apache Thrift | Parquet metadata encoding (Arrow dependency) | Apache License 2.0 |
| libzip | Excel (.xlsx) reading and writing | BSD 3-Clause |
| zlib | Compression (libzip and Arrow dependency) | zlib License |
| zstd, lz4, snappy, brotli | Parquet column compression (Arrow dependencies) | BSD 3-Clause or MIT |
| utf8proc, re2, xsimd | String handling in Arrow | MIT, BSD 3-Clause |
| SQLite | SQL on tables | Public domain |
| curl | Loading data from http and https URLs | curl License (MIT-style) |

These libraries are built from source with vcpkg for each platform, so their
transitive dependencies carry the licenses of the pinned vcpkg ports. On macOS
and Linux, SQLite and curl come from the operating system and are not included.
The full license text of every bundled library is in the vcpkg port that
supplied it. LibTorch is never included; see `LICENSE_PYTORCH` for the notice
that accompanies the Torch bridge.

## Code adopted from randraw.m

Parts of the distribution samplers in
`PlussMa/Stats/distributions/distr.cpp` are adopted from `randraw.m` by
Alex Bar-Guy and Alexander Podgaetsky, used under the following license.

```text
Copyright (c) 2005, Alex Bar-Guy
All rights reserved.

Redistribution and use in source and binary forms, with or without
modification, are permitted provided that the following conditions are
met:

* Redistributions of source code must retain the above copyright
notice, this list of conditions and the following disclaimer.
* Redistributions in binary form must reproduce the above copyright
notice, this list of conditions and the following disclaimer in
the documentation and/or other materials provided with the distribution

THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS"
AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE
IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE
ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT OWNER OR CONTRIBUTORS BE
LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR
CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF
SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS
INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN
CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE)
ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE
POSSIBILITY OF SUCH DAMAGE.
```

## Inspiration, benchmarks and trademarks

PlussII was inspired by PyTorch, MATLAB, scikit-learn and other scientific
libraries. They were also used as benchmarks, to test and authenticate the
correctness of PlussII's own source code.

MATLAB and Simulink are registered trademarks of The MathWorks, Inc. PyTorch is
a trademark of The Linux Foundation. Microsoft Excel and Windows are trademarks
of Microsoft Corporation. NVIDIA and CUDA are trademarks of NVIDIA Corporation.
Apple, macOS and Metal are trademarks of Apple Inc. Tableau is a trademark of
Salesforce, Inc. All other names are the property of their owners. PlussII is
not affiliated with, endorsed by, or sponsored by any of them; their names are
used only to say what PlussII was inspired by, compared with, or reads and
writes.
