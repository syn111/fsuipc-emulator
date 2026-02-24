#pragma once

#ifdef _DEBUG
#include <cstdio>

namespace Debug {
    void InitConsole();
}

#define DPRINT(...) std::printf(__VA_ARGS__)
#else
#define DPRINT(...)
namespace Debug {
    inline void InitConsole() {}
}
#endif
