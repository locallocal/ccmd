<p align="center">
  <picture>
    <source media="(prefers-color-scheme: dark)" srcset="images/logo-dark.svg">
    <img src="images/logo-light.svg" alt="ccmd" width="340">
  </picture>
</p>

# ccmd

[English](../README.md)

`ccmd` 是一个支持 C++11 及以上版本的 header-only 命令行框架。它在
[`cflag`](https://github.com/locallocal/cflag) 的参数解析和类型转换能力之上，
提供命令、嵌套子命令、回调函数以及自动生成的帮助信息。统一的
`var<T>` / `varp<T>` 模板 API 覆盖所有受支持的值类型。

## 功能特性

- header-only 的 `ccmd` API 和 CMake 接口目标
- 支持命令和任意层级的嵌套子命令
- 支持长选项和短选项
- 通过类型安全模板支持 `bool`、所有整数和浮点类型、`std::string`，
  以及借助 `cflag::flag_traits<T>` 自定义的类型
- 内置 `--flag-file`，支持从 JSON、YAML 或 gflags 格式的文件加载选项
- 支持位置参数和 `--` 选项终止符
- 支持命令回调和自动生成帮助信息
- 公共 API 兼容 C++11
- 可选的 C++20 模块：`import ccmd;`

## 环境要求

- 支持 C++11 的编译器
- CMake 3.16 或更高版本
- `cflag` Git 子模块（v0.0.2 或更高版本，header-only）

克隆仓库时可以同时初始化依赖：

```bash
git clone --recurse-submodules https://github.com/locallocal/ccmd.git
cd ccmd
```

如果仓库已经克隆，可以执行：

```bash
git submodule update --init --recursive
```

`ccmd` 和 `cflag` 都是 header-only 的，不需要编译或链接任何库文件。导出的
`ccmd::ccmd` 是一个 CMake 接口目标，它会向使用方传递自身以及 `cflag`
的头文件路径。

## 快速开始

```cpp
#include <ccmd.h>

#include <iostream>
#include <memory>

int main(int argc, char *argv[]) {
    auto command = std::make_shared<ccmd::command>(
        "server",
        "server --port=8080",
        "server [options]",
        "Start the example server.",
        "start a server",
        [](const std::shared_ptr<ccmd::command> &active) {
            std::cout << "verbose: " << std::boolalpha
                      << active->var<bool>("verbose") << '\n';
            std::cout << "port: " << active->var<int>("port") << '\n';
        }
    );

    command->varp("verbose", "v", false, "enable verbose output");
    command->varp("port", "p", 8080, "server port");
    command->execute(argc, argv);
}
```

构建并运行仓库中的示例：

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
./build/ccmd-example --help
```

请使用 `std::make_shared` 创建命令对象。命令回调内部会调用
`shared_from_this()`，因此命令必须由 `std::shared_ptr` 管理。

## 子命令

通过 `add_subcommand` 注册子命令：

```cpp
auto root = std::make_shared<ccmd::command>(
    "server",
    "server start --port=8080",
    "server <command> [options]",
    "Manage the server.",
    "server management"
);

auto start = std::make_shared<ccmd::command>(
    "start",
    "server start --port=8080",
    "server start [options]",
    "Start the server process.",
    "start the server",
    [](const std::shared_ptr<ccmd::command> &active) {
        std::cout << "port: " << active->var<int>("port") << '\n';
    }
);

start->varp("port", "p", 8080, "server port");
root->add_subcommand(start);
root->execute(argc, argv);
```

子命令可以继续包含自己的子命令。每个命令拥有独立的选项集合，并且只接收
属于自己的位置参数。

## 选项

选项使用以下模板操作：

- `var<T>(name, default_value, usage)`：注册长选项。
- `varp<T>(name, short_name, default_value, usage)`：为同一个选项同时注册长名称
  和短名称。
- `var<T>(name)`：读取解析后的值，并校验读取类型是否与注册类型一致。

```cpp
command->varp("verbose", "v", false, "enable verbose logging");
command->varp("port", "p", 8080, "server port");
command->var("ratio", 0.5F, "sampling ratio");
command->varp<std::string>(
    "config", "c", "server.conf", "configuration file");

bool verbose = command->var<bool>("verbose");
int port = command->var<int>("p"); // 长名称和短名称均可用于读取。
float ratio = command->var<float>("ratio");
std::string config = command->var<std::string>("config");
```

注册模板会根据默认值推导 `T`。默认值为字符串字面量时，需要显式指定
`std::string`。值的转换与校验均委托给 `cflag::flag_traits<T>`，因此 `cflag`
支持的所有类型都可以使用：`bool`、所有字符、整数和浮点类型（包括
`<cstdint>` 中的定宽别名）、`std::nullptr_t` 以及 `std::string`。整数会做范围
检查，不允许部分解析。注册没有 `flag_traits` 特化的类型会在编译期报错。

`help`、`h` 和 `flag-file` 这三个名称由 `cflag` 保留，注册它们会输出诊断信息
并终止程序。

### 自定义值类型

特化 `cflag::flag_traits<T>` 后即可通过 `var<T>` / `varp<T>` 注册自定义类型：

```cpp
enum class mode { safe, fast };

namespace cflag {
template <>
struct flag_traits<mode> {
    static const std::string &type_name() {
        static const std::string name = "mode";
        return name;
    }
    static std::string format(mode value) { return value == mode::safe ? "safe" : "fast"; }
    static bool parse(const std::string &text, mode &value) {
        if (text == "safe") { value = mode::safe; return true; }
        if (text == "fast") { value = mode::fast; return true; }
        return false; // 解析失败时不要修改 value
    }
    static bool has_implicit_value() { return false; }
};
} // namespace cflag

command->varp("mode", "m", mode::safe, "execution mode");
mode execution_mode = command->var<mode>("mode");
```

### 支持的选项形式

```text
--port=8080       带值的长选项
-p 8080           短选项和值分开传递
-p8080            短选项和值紧凑传递
--verbose         布尔选项，等价于 --verbose=true
-abc              合并多个布尔短选项
--flag-file=FILE  从文件加载选项（见下文）
--                停止解析选项
```

使用 `-h`、`--help` 或 `help [command]` 显示自动生成的帮助信息。帮助信息中的
子命令和选项（包括内置的 `--help` 和 `--flag-file`）按列对齐，每行最长不超过
100 个字符。

### 选项文件

每个命令都接受 `--flag-file=<path>`。文件会在命令行中出现的位置被应用，
因此后续参数可以覆盖文件中的值；文件内部也可以通过 `flag-file` 继续引用
其他文件（最多嵌套 16 层）。格式根据扩展名（`.json`、`.yaml`、`.yml`）
判断，否则根据内容自动识别：

```yaml
# server.yaml
port: 8080
verbose: true
```

```json
{"port": 8080, "verbose": true}
```

```text
# server.gflags
--port=8080
--verbose
```

只接受扁平的键值对内容；嵌套对象、列表和 `null` 会被拒绝并输出诊断信息。
如需在代码中加载文件，可调用 `command->flag_set()->parse_file(path)`。

## 位置参数

可以在回调函数内或命令执行后通过 `args()` 读取位置参数：

```cpp
for (const std::string &arg : command->args()) {
    std::cout << arg << '\n';
}
```

每次调用 `execute` 前都会清空已有的位置参数。`--` 之后的所有参数都会被
视为位置参数。

## CMake 集成

### 通过子目录引入

```cmake
add_subdirectory(path/to/ccmd)
target_link_libraries(my_app PRIVATE ccmd::ccmd)
```

当 `ccmd` 不是顶层项目时，示例程序默认不会构建。

### 安装后通过 `find_package` 使用

安装头文件以及 CMake 包配置：

```bash
cmake -S . -B build \
  -DCMAKE_BUILD_TYPE=Release \
  -DCCMD_BUILD_EXAMPLES=OFF
cmake --build build --parallel
cmake --install build --prefix /path/to/prefix
```

在使用方项目中加载安装后的包：

```cmake
find_package(ccmd CONFIG REQUIRED)
target_link_libraries(my_app PRIVATE ccmd::ccmd)
```

如果安装目录不在 CMake 的默认搜索路径中，请设置 `CMAKE_PREFIX_PATH`，
或者通过 `-Dccmd_DIR=...` 指定配置文件目录。

### C++20 模块

配置时加上 `-DCCMD_BUILD_MODULE=ON` 即可构建 `ccmd::module` 目标，从而使用
`import ccmd;`。它需要 CMake 3.28 及以上版本、Ninja 或 Visual Studio 生成器，
以及支持模块的编译器（已在 GCC 15 和 Clang 21 上测试）。header-only 的
`ccmd::ccmd` 目标保持不变，依然面向 C++11。

```bash
cmake -S . -B build-module -G Ninja -DCCMD_BUILD_MODULE=ON
cmake --build build-module --parallel
./build-module/ccmd-module-example help serve
```

```cmake
add_subdirectory(path/to/ccmd)  # 需开启 CCMD_BUILD_MODULE
target_link_libraries(my_app PRIVATE ccmd::module)
```

```cpp
#include <iostream>
#include <memory>

import ccmd;

int main(int argc, char *argv[]) {
    auto command = std::make_shared<ccmd::command>(
        "server", "server --port=8080", "server [options]",
        "Start the example server.", "start a server",
        [](const std::shared_ptr<ccmd::command> &active) {
            std::cout << "port: " << active->var<int>("port") << '\n';
        });
    command->varp("port", "p", 8080, "server port");
    command->execute(argc, argv);
}
```

模块导出 `ccmd::command` 以及与之配合使用的 `cflag` 类型（`flag_traits`、
`flag_set`、`flag`、`value`、`c_value`、`flag_file_format`），因此自定义值类型
仍然通过特化 `cflag::flag_traits<T>` 来注册。请把标准库头文件放在
`import ccmd;` 之前：GCC 在 import 之后再包含部分标准头文件时会报错。开启该
选项安装后，包中还会导出 `ccmd::module`；使用方需要 CMake 3.28 及以上版本，并会
自行编译安装的模块接口文件。

## 构建与测试

项目提供了覆盖常用开发流程的构建脚本：

```bash
./build.sh             # Release 构建
./build.sh --debug     # Debug 构建
./build.sh --test      # 构建并运行全部测试
./build.sh --cov       # 运行测试并生成 cov/index.html
./build.sh --module    # 在 build-module/ 中构建 C++20 模块并运行全部测试
./build.sh --clean
```

生成覆盖率报告还需要安装 `lcov` 和 `genhtml`。

等价的测试命令：

```bash
cmake -S . -B build \
  -DCMAKE_BUILD_TYPE=Debug \
  -DCCMD_BUILD_TESTS=ON
cmake --build build --parallel
ctest --test-dir build --output-on-failure
```

测试构建会优先使用系统中已安装的 GoogleTest；如果未找到，则下载项目固定
版本的 GoogleTest。

### CMake 选项

| 选项 | 默认值 | 用途 |
| --- | --- | --- |
| `CCMD_BUILD_EXAMPLES` | 顶层构建时开启 | 构建 `ccmd-example` |
| `CCMD_BUILD_TESTS` | 关闭 | 构建 GoogleTest 测试套件 |
| `CCMD_FETCH_TEST_DEPS` | 开启 | 找不到 GoogleTest 时自动下载 |
| `CCMD_BUILD_MODULE` | 关闭 | 构建 C++20 模块目标 `ccmd::module` 及其示例和测试 |
| `CCMD_ENABLE_COVERAGE` | 关闭 | 启用 GCC/Clang 覆盖率插桩 |

## 错误处理

调用 `execute` 时没有传入程序名称、添加空的子命令，或者注册选项时长名称和
短名称均为空，会抛出 `std::invalid_argument`。无效选项、无效值、重复或保留的
名称、多字符的短名称、读取类型不匹配、无法读取的选项文件或未知子命令会输出
诊断信息，并以非零状态码退出。`-h`、
`--help` 和有效的 `help` 命令在输出帮助信息后会正常退出。

## 许可证

本项目使用 Apache License 2.0，详见 [LICENSE](../LICENSE)。
