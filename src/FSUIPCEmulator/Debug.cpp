#ifdef _DEBUG
#include <windows.h>
#include <cstdio>
#include <iostream>
#include "Debug.h"

namespace Debug {

void InitConsole()
{
    if (AllocConsole())
    {
        FILE* fp;
        freopen_s(&fp, "CONOUT$", "w", stdout);
        freopen_s(&fp, "CONOUT$", "w", stderr);
        freopen_s(&fp, "CONIN$", "r", stdin);

        std::ios::sync_with_stdio();

        // Optional: Set console title
        SetConsoleTitle("FSUIPCEmulator Debug Console");
    }
}

} // namespace Debug

#endif // _DEBUG
