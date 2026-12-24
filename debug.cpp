// src/debug.cpp
// D 模块调试占位。
// 冻结公共头未提供 debug 接口；正式渲染路径不调用 printf/fopen。
// 若后续新增 include/sr/debug.h，请在此实现其中声明的函数。

static_assert(true, "sr debug placeholder");