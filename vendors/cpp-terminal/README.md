# cpp-terminal (vendored subset)

This directory contains the terminal input subset of
[cpp-terminal](https://github.com/jupyter-xeus/cpp-terminal), used only by
`src/core/input.cc`.

- Upstream commit: `84a246dbcc651c45f2197ae2a1788a8ca5be8e45`
- License: MIT, see `LICENSE`
- The upstream CMake-generated `version.cpp` is replaced by a small checked-in
  version so the project can build with both CMake and xmake without a
  configure-time code generator.

Only the sources required for raw terminal input and terminal restoration are
vendored. The public headers are kept for the subset API.

Local changes:

- Disabled the upstream cursor-position (DSR) probe used to guess UTF-8
  support. It blocks on terminals that do not answer DSR, including plain
  pipes and test ptys. Linux terminals are treated as UTF-8.
- Silenced two unused-variable warnings in `private/signals.cpp`.
