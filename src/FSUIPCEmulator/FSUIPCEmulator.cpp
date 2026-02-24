#include <Windows.h>
#include <math.h>

#include "IPCuser.h"
#include "FlightData.h"

#include "FSUIPCEmulator.h"
#include "Debug.h"
#include "resource.h"

#define FSUIPCEMULATOR_VERSION	"1.0"
#define FSUIPC_CLASS_NAME		"FS98MAIN"

constexpr float RTD = 57.2957795f;
constexpr float DTR = 0.01745329f;
constexpr float EARTH_RADIUS_FT = 2.09257E7f;		// Mean Equatorial Radius
constexpr float FT_PER_MINUTE = 6087.03141f;		// Feet per Minute of Latitude (Or Longitude at Equator)							
constexpr float MINUTE_PER_FT = 1.64283E-4f;		// Minutes of Latitude (or Longitude at Equator) per foot
constexpr float FT_PER_DEGREE = FT_PER_MINUTE * 60.0f;
constexpr float FT_PER_METER = 3.28084f;

FSUIPCEmulator::FSUIPCEmulator()
{
}

int FSUIPCEmulator::Run(HINSTANCE hInstance, int nCmdShow)
{
    // Check for running (real) FSUIPC
    if (FindWindowEx(nullptr, nullptr, "UIPCMAIN", nullptr) != nullptr ||
        FindWindowEx(nullptr, nullptr, FSUIPC_CLASS_NAME, nullptr) != nullptr)
    {
        MessageBox(nullptr, "Please ensure MS Flight Simulator is not running before starting this program", "FSUIPCEmulator", MB_OK | MB_ICONWARNING);
        return 1;
    }

    // Initialize IPC
    if (!(m_uIpcMsg = RegisterWindowMessage(FS6IPC_MSGNAME1))) {
        MessageBox(nullptr, "Failed to register FS6IPC message", "FSUIPCEmulator", MB_OK | MB_ICONERROR);
        return 1;
    }

    // Create our window
    WNDCLASSEX wcex = { sizeof(WNDCLASSEX) };
    wcex.style = CS_HREDRAW | CS_VREDRAW;
    wcex.lpfnWndProc = FSUIPCEmulator::WindowProc;
    wcex.hInstance = hInstance;
    wcex.hIcon = LoadIcon(hInstance, MAKEINTRESOURCE(IDI_ICON));
    wcex.hCursor = LoadCursor(nullptr, IDC_ARROW);
    wcex.hbrBackground = reinterpret_cast<HBRUSH>(COLOR_WINDOW + 1);
    wcex.lpszClassName = FSUIPC_CLASS_NAME;
    wcex.hIconSm = LoadIcon(wcex.hInstance, MAKEINTRESOURCE(IDI_ICON));

    if (!RegisterClassEx(&wcex))
    {
        MessageBox(nullptr, "Error registering window class", "FSUIPCEmulator", MB_OK | MB_ICONERROR);
        return 1;
    }

#ifdef _DEBUG
    Debug::InitConsole();
#endif

    m_hWnd = CreateWindow(FSUIPC_CLASS_NAME, "FSUIPCEmulator v" FSUIPCEMULATOR_VERSION,
        WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX | WS_MAXIMIZEBOX,
        CW_USEDEFAULT, CW_USEDEFAULT, 300, 100, nullptr, nullptr, hInstance, this);

    if (!m_hWnd)
    {
        auto error = GetLastError();
        MessageBox(nullptr, "Failed to create window", "FSUIPCEmulator", MB_OK | MB_ICONERROR);
        return 1;
    }

    ShowWindow(m_hWnd, nCmdShow);
    UpdateWindow(m_hWnd);

    // Message loop
    MSG msg;
    while (GetMessage(&msg, nullptr, 0, 0))
    {
        TranslateMessage(&msg);
        DispatchMessage(&msg);
    }

    return static_cast<int>(msg.wParam);
}

LRESULT CALLBACK FSUIPCEmulator::WindowProc(HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam)
{
    FSUIPCEmulator* pThis = nullptr;

    if (uMsg == WM_NCCREATE)
    {
        CREATESTRUCT* pCreate = reinterpret_cast<CREATESTRUCT*>(lParam);
        pThis = reinterpret_cast<FSUIPCEmulator*>(pCreate->lpCreateParams);
        SetWindowLongPtr(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(pThis));
    }
    else
    {
        pThis = reinterpret_cast<FSUIPCEmulator*>(GetWindowLongPtr(hwnd, GWLP_USERDATA));
    }

    if (pThis)
    {
        return pThis->HandleMessage(hwnd, uMsg, wParam, lParam);
    }

    return DefWindowProc(hwnd, uMsg, wParam, lParam);
}

LRESULT FSUIPCEmulator::HandleMessage(HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam)
{
    switch (uMsg) {
    case WM_DESTROY:
        PostQuitMessage(0);
        break;
    default:
        if (uMsg == m_uIpcMsg) {
            return ProcessRequest(static_cast<ATOM>(wParam), static_cast<unsigned>(lParam));
        }
        return DefWindowProc(hwnd, uMsg, wParam, lParam);
    }

    return 0;
}

int FSUIPCEmulator::ProcessRequest(ATOM nAtom, unsigned offset)
{
    char szName[MAX_PATH];
    if (!GlobalGetAtomName(nAtom, szName, MAX_PATH))
        return FS6IPC_MESSAGE_FAILURE;

    // RAII helper for shared memory
    struct SharedMem {
        HANDLE hMap = nullptr;
        PBYTE pView = nullptr;
        SharedMem(const char* name, DWORD access) {
            hMap = OpenFileMapping(access, TRUE, name);
            if (hMap) pView = (PBYTE)MapViewOfFile(hMap, access, 0, 0, 0);
        }
        ~SharedMem() {
            if (pView) UnmapViewOfFile(pView);
            if (hMap) CloseHandle(hMap);
        }
    };

    SharedMem ipc(szName, FILE_MAP_ALL_ACCESS);
    if (!ipc.pView) return FS6IPC_MESSAGE_FAILURE;

    SharedMem bms("FalconSharedMemoryArea", FILE_MAP_READ);
    if (!bms.pView) return FS6IPC_MESSAGE_FAILURE;

    PBYTE pRequest = ipc.pView + offset;
    int rv = FS6IPC_MESSAGE_SUCCESS;

    while (auto* pId = reinterpret_cast<PDWORD>(pRequest))
    {
        DWORD id = *pId;
        if (id == 0) break;

        if (id == FS6IPC_READSTATEDATA_ID)
        {
            auto* pHdr = reinterpret_cast<FS6IPC_READSTATEDATA_HDR*>(pRequest);
            pRequest += sizeof(FS6IPC_READSTATEDATA_HDR);
            rv = ReadBmsData(pRequest, reinterpret_cast<FlightData*>(bms.pView), pHdr->dwOffset, pHdr->nBytes);
            pRequest += pHdr->nBytes;
        }
        else if (id == FS6IPC_WRITESTATEDATA_ID)
        {
            auto* pHdr = reinterpret_cast<FS6IPC_WRITESTATEDATA_HDR*>(pRequest);
            pRequest += sizeof(FS6IPC_WRITESTATEDATA_HDR) + pHdr->nBytes;
            // Ignore write requests
        }
        else
        {
            // Error! So terminate the scan
            *pId = 0;
            rv = FS6IPC_MESSAGE_FAILURE;
        }

        if (rv != FS6IPC_MESSAGE_SUCCESS) 
            break;
    }

    return rv;
}

#define CHECK_SIZE(size) \
	if (nBytes < size) return FS6IPC_MESSAGE_FAILURE; \

int FSUIPCEmulator::ReadBmsData(PBYTE pDest, FlightData* pData, DWORD dwOffset, DWORD nBytes)
{
    DWORD nRead = 0;

    switch (dwOffset) {
    case 0x2a0: // Magnetic Variation (0 in BMS?)
        CHECK_SIZE(2);
        *reinterpret_cast<PWORD>(pDest) = 0;
        nRead += 2;
        break;

    case 0x354: // XPNDR  0x1200, 0x7777
        CHECK_SIZE(2);
        *reinterpret_cast<PWORD>(pDest) = 0x6400;
        nRead += 2;
        break;

    case 0x560:	// Latitude in FS format
        CHECK_SIZE(8);
        {
            double lat = (m_fFalconOriginLat * FT_PER_DEGREE + pData->x) / EARTH_RADIUS_FT * RTD;
            *reinterpret_cast<long long*>(pDest) = static_cast<long long>(lat / 90.0 * (10001750.0 * 65536.0 * 65536.0));
        }
        nRead += 8;
        break;

    case 0x568: // Longitude in FS format
        CHECK_SIZE(8);
        {
            double cosLat = cos((m_fFalconOriginLat * FT_PER_DEGREE + pData->x) / EARTH_RADIUS_FT);
            double lon = (((m_fFalconOriginLong * DTR * EARTH_RADIUS_FT * cosLat) + pData->y) / (EARTH_RADIUS_FT * cosLat)) * RTD;
            *reinterpret_cast<long long*>(pDest) = static_cast<long long>(lon / 360.0 * (65536.0 * 65536.0 * 65536.0 * 65536.0));
        }
        nRead += 8;
        break;

    case 0x570: // Altitude in FS format
        CHECK_SIZE(8);
        *reinterpret_cast<long long*>(pDest) = static_cast<long long>(-pData->z / FT_PER_METER * (65536.0 * 65536.0));
        nRead += 8;
        break;

    case 0x580:	// Heading in FS format
        CHECK_SIZE(4);
        {
            float hdg = pData->yaw * RTD;
            hdg += hdg < 0 ? 360.0f : 0.0f;
            *reinterpret_cast<DWORD*>(pDest) = static_cast<DWORD>(hdg / 360.0 * 65536.0 * 65536.0);
        }
        nRead += 4;
        break;

    default:
        DPRINT("Unknown offset requested: %x (%d)\n", dwOffset, nBytes);
        return FS6IPC_MESSAGE_FAILURE;
    }

    nBytes -= nRead;
    if (nBytes > 0)
        return ReadBmsData(pDest + nRead, pData, dwOffset + nRead, nBytes);

    return FS6IPC_MESSAGE_SUCCESS;
}

int CALLBACK WinMain(_In_ HINSTANCE hInstance, _In_ HINSTANCE hPrevInstance, _In_ LPSTR lpCmdLine, _In_ int nCmdShow)
{
    FSUIPCEmulator emulator;
    return emulator.Run(hInstance, nCmdShow);
}


