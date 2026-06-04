# RePlex
C++ module reloading library and runtime

This project is split into three modules (one of which is currently just a header).

1. RePlex - Header only file used for exporting modules to be reloaded and interfacing with them (provides the RePlexExport base class).
2. Test library - Library file containing some a function and variable to be exported, and a specialization of the RePlexExport class.
3. RePlexRuntime - Test executable which loads the test library, reloads it, and verifies that reloading occurred properly.

## Build instructions

After fetching the repository, run `git submodule init` followed by `git submodule update` to fetch the Google test framework which is required to run the tests.

You must have [premake5](https://github.com/premake/premake-core) installed and in your path. This library does not yet support Windows, but should function on OSX and Linux (Linux still untested at this time). To compile the program, invoke `premake5 [action]` in the root directory of the project, where "action" is a target IDE or supported build backend of your choice. For example:

```
premake5 xcode4
```

will generate an `.xworkspace` file you can open to compile and run the program in Xcode.

第一层：动态库源码（test/Test.cpp）
Test.cpp编译后变成 libRePlexTest.so 动态库文件,这是被热重载的代码
第二层：导出符号声明（test/pub/Test.h）
告诉程序：动态库里有哪些东西可以调用
第三层：热重载核心（lib/pub/RePlex.h）
ReloadLibrary()
      │
      ▼
   Unload()
      │
      ├─► dlclose()  ──► 卸载旧动态库
      │
      ▼
    Load()
      │
      ├─► dlopen()   ──► 加载新的动态库
      ├─► dlsym()    ──► 重新获取所有符号地址
      │
      ▼
   完成！后续调用 foo() 将执行新版本代码
第四层：测试程序（runtime/Main.cpp）

# 在wsl下运行
## 1. 安装编译工具和依赖
sudo apt update
sudo apt install -y build-essential make g++

## 2. 安装 Premake5（构建工具）
wget https://github.com/premake/premake-core/releases/download/v5.0.0-beta2/premake-5.0.0-beta2-linux.tar.gz
tar -xzf premake-5.0.0-beta2-linux.tar.gz
sudo mv premake5 /usr/local/bin/

## 3. 进入项目目录（根据你的实际路径调整）
cd /mnt/d/Vs_CodeSources/CC++/RePlex

## 4. 初始化并更新 GoogleTest 子模块
git submodule init
git submodule update

## 将 macOS 的动态库扩展名 .dylib 改为 Linux 的 .so
sed -i 's/libRePlexTest.dylib/libRePlexTest.so/g' test/pub/Test.h

## 验证修改是否成功
grep "GetPath" test/pub/Test.h -A 3

## 生成 Makefile
premake5 gmake2

## 清理之前的编译产物
make clean

## 编译 Debug 版本
make config=debug

## 验证编译产物是否生成
ls -la bin/Debug/

## 设置动态库搜索路径（必须）
export LD_LIBRARY_PATH=./bin/Debug:$LD_LIBRARY_PATH

## 运行测试程序
./bin/Debug/RePlexRuntime
