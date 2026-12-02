# calc_lite

一个 C11 命令行计算器。数值以任意精度整数和有理数表示。核心计算部分同时提供为静态库 `calc_core`。

## 构建与测试

需要 CMake 3.20 以上和支持 C11 的编译器。

```bash
cmake -S . -B build
cmake --build build
ctest --test-dir build --output-on-failure
```

测试分为大整数、有理数、表达式求值、命令行输出四个目标。

打开调试模式后，每个函数的进入和退出会打印到 stderr，部分函数还会带上标量参数：

```bash
cmake -S . -B build-debug -DCALC_DEBUG=ON
cmake --build build-debug
./build-debug/calc "1+1"
```

正常构建不受影响，`DEBUG` 默认为 0。

## 运行

参数形式，每个参数是一条表达式：

```bash
$ ./build/calc "1/3 + 1/6"
0.5
$ ./build/calc "(2+3)*4" "100/8"
20
12.5
```

不带参数时进入 REPL，空行会被跳过：

```bash
$ ./build/calc
> 1/3+1/3
2/3
```

## 表达式语法

- 数字：`42`、`0.125`、`.5`、`5.`
- 运算符：`+`、`-`、`*`、`/`，以及一元正负号
- 括号：`(` 和 `)`
- 优先级从高到低：一元 `+`/`-`，`*`/`/`，二元 `+`/`-`；同级左结合

结果是精确值。分母只含 2 和 5 时输出十进制，否则输出分数：

```bash
$ ./build/calc "1/8"
0.125
$ ./build/calc "1/6"
1/6
```

## 错误输出

出错时给出行内位置，退出码按错误类别区分：`0` 表示成功，`1` 输入错误，`2` 计算错误，`3` 运行错误，`4` 未知错误。

```bash
$ ./build/calc "1/0"
error at 1: division by zero
 |	1/0
 |	 ^
$ echo $?
2
```

## 作为库使用

主要入口在 `calc.h`：

```c
#include <calc.h>

CalcError err;
CalcNum *n = calculate("1/3+1/6", &err);
if (!n) {
    /* err.kind 说明失败原因 */
}
char *s = format(n, &err);
/* ... */
free(s);
calcNumFree(n);
```

安装到本地：

```bash
cmake --install build --prefix "$HOME/.local"
```

CMake 项目：

```cmake
find_package(calc_lite CONFIG REQUIRED)
target_link_libraries(app PRIVATE calc_lite::calc_core)
```

pkg-config：

```bash
cc app.c $(pkg-config --cflags --libs calc_lite) -o app
```

直接链接：

```bash
cc -I"$HOME/.local/include/calc_lite" app.c \
   -L"$HOME/.local/lib" -lcalc_core -lm -o app
```

## 目录结构

```
src/
  calc.c calc.h      求值流水线入口
  cli.c cli.h        命令行输出，runOnce 在这里
  calc/              lexer、parser、AST、运算符表
  num/               bigint、rational、calcnum
  util/              错误与字符串工具
tests/               单元测试
calc_single.c        单文件参考实现，默认不构建
calc_lite.c          单文件参考实现，默认不构建
```

单文件版本可以单独构建，例如 `cmake --build build --target calc_single`。
