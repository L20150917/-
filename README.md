# 算式简化器正式版

**中文（Chinese）** [English（英文）](README.en.md)

宇黑工作室出品的 C++ 算式简化器正式版源码。
Linux和macOS用户暂不适配😓

- 版本：1.1.0
- 正式版界面版本号：`Version 1.1.0`（不含 Dev 后缀）
- 语言：C++98
- 主源码：`expression_simplifier.cpp`
- 测试源码：`tests/`

## 编译

```bash
g++ -std=c++98 -Wall -o simplifier expression_simplifier.cpp
```

Windows 可使用 Dev-C++ 或 g++ 编译；Android 可使用 CxxDroid 导入源码运行。
