#include <RePlex.h>      // 热重载模块
#include <Test.h>        // 测试模块
#include <cstdlib>       // std::system
#include <fstream>       // std::ofstream
#include <gtest/gtest.h> // Google Test 框架

// ========== 测试用的动态库源码（版本1） ==========
// 注意：这里是字符串形式的 C++ 代码，会被写入文件并编译
const char* g_Test_v1 =
  "#include \"pub/Test.h\"\n"
  "int bar = 3;\n"           // bar = 3
  "int foo(int x)\n"
  "{\n"
  "  return x + 5;\n"        // foo(x) = x + 5
  "}";

// ========== 测试用的动态库源码（版本2） ==========
// 修改了 bar 和 foo 的实现，用于测试热重载
const char* g_Test_v2 =
  "#include \"pub/Test.h\"\n"
  "int bar = -2;\n"          // bar = -2（改了）
  "int foo(int x)\n"
  "{\n"
  "  return x - 5;\n"        // foo(x) = x - 5（改了）
  "}";

/**
 * Google Test 测试夹具类
 * SetUp(): 每个测试运行前的准备
 * TearDown(): 每个测试运行后的清理
 */
class RePlexTest : public ::testing::Test
{
public:
  /** 测试前准备：写入版本1源码，编译，加载动态库 */
  virtual void SetUp()
  {
    WriteFile("test/Test.cpp", g_Test_v1);  // 写入版本1源码
    Compile(1);                              // 编译
    TestModule::LoadLibrary();               // 加载动态库
  }

  /** 修改源码并热重载：写入版本2源码，重新编译，重载动态库 */
  void ChangeAndReload()
  {
    WriteFile("test/Test.cpp", g_Test_v2);  // 写入版本2源码
    Compile(2);                              // 重新编译
    TestModule::ReloadLibrary();             // 热重载（核心测试点）
  }

  /** 测试后清理：卸载动态库，恢复版本1源码 */
  virtual void TearDown()
  {
    TestModule::UnloadLibrary();             // 卸载动态库
    WriteFile("test/Test.cpp", g_Test_v1);   // 恢复版本1源码
    Compile(1);                              // 重新编译
  }

private:
  /**
   * 写入文件（覆盖模式）
   * @param path 文件路径
   * @param text 要写入的文本内容
   */
  void WriteFile(const char* path, const char* text)
  {
    // std::ios_base::trunc: 如果文件存在则清空内容
    std::ofstream out(path, std::ios_base::trunc | std::ios_base::out);
    out << text;
  }

  /**
   * 编译动态库
   * @param version 版本号（1 或 2），用于避免重复编译相同版本
   */
  void Compile(int version)
  {
    if (version == m_version)
    {
      return;  // 版本相同，无需重新编译
    }

    m_version = version;
    // 调用 make 命令编译，成功返回 0
    EXPECT_EQ(std::system("make"), 0);
    sleep(1);  // 等待文件系统同步（避免编译冲突）
  }

  int m_version = 1;  // 当前已编译的版本
};

// ========== 测试用例1：变量热重载 ==========
// 测试动态库中的全局变量能否在重载后更新
TEST_F(RePlexTest, VariableReload)
{
  // 初始版本：bar = 3
  EXPECT_EQ(TestModule::GetBar(), 3);
  
  // 热重载到版本2：bar = -2
  ChangeAndReload();
  
  // 验证 bar 已更新为 -2
  EXPECT_EQ(TestModule::GetBar(), -2);
}

// ========== 测试用例2：函数热重载 ==========
// 测试动态库中的函数能否在重载后更新
TEST_F(RePlexTest, FunctionReload)
{
  // 初始版本：foo(4) = 4 + 5 = 9
  EXPECT_EQ(TestModule::Foo(4), 9);
  
  // 热重载到版本2：foo(4) = 4 - 5 = -1
  ChangeAndReload();
  
  // 验证 foo 函数已更新为新的实现
  EXPECT_EQ(TestModule::Foo(4), -1);
}

// ========== 程序入口 ==========
int main(int argc, char** argv)
{
  // 初始化 Google Test 框架
  ::testing::InitGoogleTest(&argc, argv);
  
  // 运行所有测试用例
  return RUN_ALL_TESTS();
}