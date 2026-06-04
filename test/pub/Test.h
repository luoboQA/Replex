#pragma once

#include <RePlex.h>  // 包含热重载基类

// ========== 导出符号声明 ==========
// extern "C" 防止 C++ 名称修饰（name mangling），确保符号名与字符串"foo"/"bar"匹配
extern "C"
{
  int foo(int);      // 导出函数
  extern int bar;    // 导出全局变量
}

// ========== 符号表 ==========
// 定义需要从动态库中获取的符号列表
// 索引 0: "foo" 函数, 索引 1: "bar" 变量
std::array<std::pair<const char*, void*>, 2> g_exports = {
  std::make_pair("foo", nullptr),   // 函数符号
  std::make_pair("bar", nullptr)    // 变量符号
};

/**
 * 测试模块类
 * 继承自 RePlexModule，实现具体的符号访问接口
 */
class TestModule : public RePlexModule<TestModule, g_exports.size()>
{
public:
  /** 调用 foo 函数（类型安全的封装） */
  static int Foo(int input)
  {
    // 索引 0: foo 函数, 返回值 int, 参数 int
    return GetInstance().Execute<0, int, int>(input);
  }

  /** 获取 bar 变量的值 */
  static int GetBar()
  {
    // 索引 1: bar 变量, 类型 int
    return *GetInstance().GetVar<1, decltype(bar)>();
  }

  /** 构造函数：传递符号表给基类 */
  TestModule() : RePlexModule(g_exports) {}

  /** 返回动态库文件路径（平台相关） */
  virtual const char* GetPath() const override
  {
    // Linux: .so, macOS: .dylib, Windows: .dll
    return "bin/Debug/libRePlexTest.so";
  }
};
