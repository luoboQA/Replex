#pragma once

#include <array>
#include <unordered_map>
#include <string>
#include <dlfcn.h>      // Linux/macOS 动态库加载函数：dlopen, dlsym, dlclose
#include <iostream>
#include <cassert>

/**
 * 热重载模块基类（模板类）
 * @tparam E 派生类类型（CRTP 模式）
 * @tparam NumSymbols 需要导出的符号数量
 * 
 * 功能：管理动态库的加载、卸载、重载，并提供类型安全的符号访问
 */
template <typename E, size_t NumSymbols>
class RePlexModule
{
public:
  // 符号数组类型：存储 {符号名, 函数指针/变量指针}
  using SymbolArray = std::array<std::pair<const char*, void*>, NumSymbols>;

  // ========== 静态接口（对外暴露） ==========
  
  /** 加载动态库 */
  static void LoadLibrary() { GetInstance().Load(); }
  
  /** 重新加载动态库（先卸载再加载，实现热重载） */
  static void ReloadLibrary() { GetInstance().Reload(); }
  
  /** 卸载动态库 */
  static void UnloadLibrary() { GetInstance().Unload(); }

  /** 获取单例实例（CRTP 模式保证每个派生类有独立实例） */
  static E& GetInstance()
  {
    static E instance;  // 线程安全的静态局部变量（C++11 起）
    return instance;
  }

  /** 获取动态库路径（纯虚函数，由派生类实现） */
  virtual const char* GetPath() const = 0;

protected:
  /** 构造函数：接收符号数组引用 */
  RePlexModule(SymbolArray& symbols) : m_symbols(symbols) {}

  /**
   * 执行动态库中的函数
   * @tparam Index 符号在数组中的索引（编译期确定）
   * @tparam Ret 函数返回值类型
   * @tparam Args 函数参数类型包
   * @param args 函数参数
   * @return 函数返回值
   */
  template <size_t Index, typename Ret, typename... Args>
  Ret Execute(Args... args)
  {  
    // 索引0 → m_symbols[0] = {"foo", 0x7f8a4c0023a0}
    static_assert(Index >= 0 && Index < NumSymbols, "Out of bounds symbol index");

    auto symbol = m_symbols[Index];
    // 将 void* 转换为函数指针并调用
    // 0x7f8a4c0023a0 变成 int(*)(int) 类型，并调用函数 参数为（args....）
    return reinterpret_cast<Ret(*)(Args...)>(symbol.second)(args...);
  }

  /**
   * 获取动态库中的全局变量
   * @tparam Index 符号在数组中的索引
   * @tparam T 变量类型
   * @return 变量指针
   */
  template <size_t Index, typename T>
  T* GetVar()
  {
    static_assert(Index >= 0 && Index < NumSymbols, "Out of bounds symbol index");

    auto symbol = m_symbols[Index];
    return static_cast<T*>(symbol.second);
  }

private:
  // ========== 内部实现 ==========
  
  /** 加载动态库并获取所有符号地址 */
  void Load()
  {
    // RTLD_NOW: 立即解析所有未定义符号（失败时返回 NULL）
    m_libHandle = dlopen(GetPath(), RTLD_NOW);
    assert(m_libHandle && "Failed to load library");  // 加载失败则断言
    LoadSymbols();  // 获取所有符号地址
  }

  /** 卸载动态库 */
  void Unload()
  {
    dlclose(m_libHandle);  // 引用计数减1，为0时真正卸载
    m_libHandle = nullptr;
    UnloadSymbols();  // 清空符号地址
  }

  /** 热重载：先卸载再加载（核心功能） */
  void Reload()
  {
    Unload();
    Load();
  }

  /** 从动态库中获取所有符号地址 */
  void LoadSymbols()
  {
    for (auto&& symbol : m_symbols)
    {
      // dlsym: 根据符号名获取地址
      symbol.second = dlsym(m_libHandle, symbol.first);
    }
  }

  /** 清空所有符号地址 */
  void UnloadSymbols()
  {
    for (auto&& symbol : m_symbols)
    {
      symbol.second = nullptr;
    }
  }

  // ========== 成员变量 ==========
  void* m_libHandle;        // 动态库句柄（dlopen 返回值）
  SymbolArray& m_symbols;   // 符号数组引用（指向派生类中的静态数组）
};
