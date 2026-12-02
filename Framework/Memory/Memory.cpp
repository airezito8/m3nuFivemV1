#include "Memory.h"

bool Memory::AttachProcess(const char* targetName, InitMode init_mode)
{
    if (init_mode == WINDOW_TITLE || init_mode == WINDOW_CLASS)
    {
        HWND hWnd = init_mode == WINDOW_TITLE
            ? FindWindowA(nullptr, targetName)
            : FindWindowA(targetName, nullptr);

        if (!hWnd) {
            OutputDebugStringA("[Memory] FiveM window not found, waiting...\n");
            return false;
        }

        GetWindowThreadProcessId(hWnd, &m_dwPID);
    }
    else if (init_mode == PROCESS_NAME)
    {
        PROCESSENTRY32 process = GetProcess(targetName);

        if (process.th32ProcessID == 0) {
            OutputDebugStringA("[Memory] FiveM process not found, waiting...\n");
            return false;
        }

        m_dwPID = process.th32ProcessID;
    }

    m_hProcess = OpenProcess(
        PROCESS_VM_READ | PROCESS_VM_WRITE | PROCESS_VM_OPERATION | PROCESS_QUERY_INFORMATION,
        FALSE, m_dwPID);

    if (!m_hProcess) {
        OutputDebugStringA("[Memory] OpenProcess failed (run as administrator?).\n");
        return false;
    }

    char ModuleName[128]{};
    GetModuleBaseNameA(m_hProcess, nullptr, ModuleName, sizeof(ModuleName));
    m_gClientBaseAddr = GetModuleBase(ModuleName);

    return true;
}

void Memory::DetachProcess()
{
    CloseHandle(m_hProcess);
}

std::string Memory::GetModuleName()
{
    char pModule[128]{};
    GetModuleBaseNameA(m.m_hProcess, nullptr, pModule, sizeof(pModule));
    return std::string(pModule);
}

uintptr_t Memory::FindPattern(const std::vector<uint8_t>& read_data, const std::string pattern, int offset, int extra)
{
    std::vector<uint8_t> bytes;
    std::istringstream patternStream(pattern);
    std::string byteStr;

    while (patternStream >> byteStr) {
        if (byteStr == "?" || byteStr == "??")
            bytes.push_back(0);
        else
            bytes.push_back(static_cast<uint8_t>(strtol(byteStr.c_str(), nullptr, 16)));
    }

    for (size_t i = 1000000; i < read_data.size(); ++i)
    {
        bool patternMatch = true;
        for (size_t j = 0; j < bytes.size(); ++j)
        {
            if (bytes[j] != 0 && read_data[i + j] != bytes[j])
            {
                patternMatch = false;
                break;
            }
        }

        if (patternMatch) {
            uintptr_t patternAddress = m_gClientBaseAddr + i;
            int32_t of;
            ReadProcessMemory(m_hProcess, reinterpret_cast<LPCVOID>(patternAddress + offset), &of, sizeof(of), nullptr);
            uintptr_t result = patternAddress + of + extra;
            return (result - m_gClientBaseAddr);
        }
    }

    return 0; // pattern not found
}


MODULEINFO Memory::GetModuleInfo(const std::string moduleName)
{
    DWORD cb;
    HMODULE hMods[256]{};
    MODULEINFO modInfo{};

    if (EnumProcessModules(m_hProcess, hMods, sizeof(hMods), &cb)) 
    {
        for (unsigned int i = 0; i < (cb / sizeof(HMODULE)); i++) 
        {
            char szModName[MAX_PATH];
            if (GetModuleBaseNameA(m_hProcess, hMods[i], szModName, sizeof(szModName) / sizeof(char)))
            {
                if (moduleName == szModName) {
                    GetModuleInformation(m_hProcess, hMods[i], &modInfo, sizeof(modInfo));
                    break;
                }
            }
        }
    }

    return modInfo;
}

uintptr_t Memory::GetModuleBase(const std::string moduleName)
{
    MODULEENTRY32 entry{};
    entry.dwSize = sizeof(MODULEENTRY32);
    const auto snapShot = CreateToolhelp32Snapshot(TH32CS_SNAPMODULE, m_dwPID);

    while (Module32Next(snapShot, &entry))
    {
        if (!moduleName.compare(entry.szModule))
        {
            CloseHandle(snapShot);
            return reinterpret_cast<uintptr_t>(entry.modBaseAddr);
        }
    }

    if (snapShot)
        CloseHandle(snapShot);

    return reinterpret_cast<uintptr_t>(entry.modBaseAddr);
}

MODULEENTRY32 Memory::GetModule(const std::string moduleName)
{
    MODULEENTRY32 entry{};
    entry.dwSize = sizeof(MODULEENTRY32);
    const auto snapShot = CreateToolhelp32Snapshot(TH32CS_SNAPMODULE, m_dwPID);

    while (Module32Next(snapShot, &entry))
    {
        if (!moduleName.compare(entry.szModule))
        {
            CloseHandle(snapShot);
            return entry;
        }
    }

    if (snapShot)
        CloseHandle(snapShot);

    return entry;
}


PROCESSENTRY32 Memory::GetProcess(const std::string processName)
{
    PROCESSENTRY32 entry{};
    entry.dwSize = sizeof(PROCESSENTRY32);
    const auto snapShot = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, NULL);

    while (Process32Next(snapShot, &entry))
    {
        if (!processName.compare(entry.szExeFile))
        {
            CloseHandle(snapShot);
            return entry;
        }
    }

    CloseHandle(snapShot);

    return PROCESSENTRY32();
}

Memory m;