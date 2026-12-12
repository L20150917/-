# Expression Simplifier Release

[中文（Chinese）](README.md) **English（英文）**

Release source code of the C++ Expression Simplifier by Yuhei Studio.
Linux and macOS users are not supported for the time being.😓

- Version: 1.1.0
- Release interface version: `Version 1.1.0` (without the Dev suffix)
- Language: C++98
- Main source file: `expression_simplifier.cpp`
- Test sources: `tests/`

## Build

```bash
g++ -std=c++98 -Wall -o simplifier expression_simplifier.cpp
```

On Windows, use Dev-C++ or g++. On Android, import the source into CxxDroid and run it.
