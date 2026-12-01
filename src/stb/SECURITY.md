# Local image safety checks

The 16-bit conversion uses the upstream checked allocation from
[stb commit 1da9ade](https://github.com/nothings/stb/blob/1da9ade1e66195252114f5da497f244704a6c58d/stb_image.h#L1884).
The existing upstream license remains in each header.

The resize patch rejects dimensions, strides, transforms, and scratch sizes
that exceed the library's signed offsets. It keeps negative strides and uses
signed pointer offsets for backward rows.

The native security workflow runs address and undefined-behavior checks on
Linux and macOS. It checks rejected inputs before allocation and compares
1,600 normal resize cases with the original headers at commit `8b59ee8`.
The comparison uses the same compiler on each runner.

The SIMD tests check UTF-16 and UTF-32 capacity for every implementation that
the runner can execute. The app still disables ICELAKE. A separate Linux test
build enables it and runs its cases only when the CPU supports it.
