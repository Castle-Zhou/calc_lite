# calc_lite

一个 C11 命令行计算器。数值以任意精度整数、有理数和二进制高精度浮点表示。核心计算部分同时提供为静态库 `calc_core`。

## 构建与测试

需要 CMake 3.20 以上和支持 C11 的编译器。

```bash
cmake -S . -B build
cmake --build build
ctest --test-dir build --output-on-failure
```

测试分为大整数、有理数、浮点、CalcNum、表达式求值、Parser、命令行输出七个目标。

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

- 精确数字：`42`、`0.125`、`.5`、`5.`
- 浮点数字：十进制形式加 `d` 后缀，如 `1.5d`、`1e3d`、`1.5e-2d`
- 运算符：`+`、`-`、`*`、`/`、`^`，以及一元正负号
- 括号：`(` 和 `)`
- 优先级从高到低：`^`（右结合），一元 `+`/`-`，`*`/`/`，二元 `+`/`-`；同级左结合

不含 `d` 的字面量走精确有理数；只要表达式里出现浮点，运算结果就是浮点。浮点默认使用 256 位有效二进制位，输出带 `d` 后缀，并采用能往返到同一浮点值的最短十进制表示。分母只含 2 和 5 的精确值输出十进制，否则输出分数：

```bash
$ ./build/calc "1/8"
0.125
$ ./build/calc "1/6"
1/6
$ ./build/calc "1.5d + 0.25d"
1.75d
$ ./build/calc "1e3d"
1000d
```

`1e3` 这种不带 `d` 的指数写法目前不是合法字面量，需要写成 `1e3d`。

`^` 支持整数指数和有理指数。有理指数会先约分，并检查底数的分子、分母是否都是分母次数的完全幂；能开尽就返回精确有理数，开不尽则用 BigFloat 近似（默认 256 位）：

```bash
$ ./build/calc "2^3^2"
512
$ ./build/calc "4^(1/2)"
2
$ ./build/calc "(8/27)^(2/3)"
4/9
$ ./build/calc "2^(1/2)"
1.414213562373095...d
```

负底数只有奇数次根在实数域内有定义，偶次根会报 `ERR_UNDEFINED`。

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

需要在运行时指定浮点精度时用 `calculateWithPrec(expr, bits, err)`；`calculate` 等价于 256 位。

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
  calc/              lexer、parser、AST、eval、运算符表
  num/               bigint、rational、bigfloat、calcnum
  util/              错误与字符串工具
tests/               单元测试
calc_single.c        单文件参考实现，默认不构建
calc_lite.c          单文件参考实现，默认不构建
```

单文件版本可以单独构建，例如 `cmake --build build --target calc_single`。

`num/bigfloat.c` 提供独立的二进制高精度浮点数 `BigFloat`，支持四则运算、解析和格式化，目前尚未接入表达式求值。
