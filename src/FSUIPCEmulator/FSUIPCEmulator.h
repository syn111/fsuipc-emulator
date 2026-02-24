#pragma once

#include <Windows.h>

#include "FlightData.h"

class FSUIPCEmulator
{
public:
    FSUIPCEmulator();
    ~FSUIPCEmulator() = default;

    // Delete copy and move
    FSUIPCEmulator(const FSUIPCEmulator&) = delete;
    FSUIPCEmulator& operator=(const FSUIPCEmulator&) = delete;

    int Run(HINSTANCE hInstance, int nCmdShow);

private:
    static LRESULT CALLBACK WindowProc(HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam);
    LRESULT HandleMessage(HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam);

    int ProcessRequest(ATOM nAtom, unsigned offset);
    int ReadBmsData(PBYTE pDest, FlightData* pData, DWORD dwOffset, DWORD nBytes);

    HWND m_hWnd = nullptr;
    UINT m_uIpcMsg = 0;

    // Origin coordinates
    float m_fFalconOriginLat = 33.8437500f;
    float m_fFalconOriginLong = 123.000000f;
};
