#define UNICODE
#define _UNICODE
#include <windows.h>
#include <shlobj.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <wchar.h>

static const wchar_t configName[] = L"USER.CFG";
static const wchar_t portableFolder[] = L"SAVEDATA";
static const char portableConfig[] = "SAVEDATA\\USER.CFG";
static const BYTE defaultConfig[] = {
    // USER.CFG contains four length-prefixed blocks. The last is the old external path.
    72, 0,
    1, 1, 1, 1, 1, 2, 0, 0, 0, 1, 0, 0, 0, 1, 0, 0,
    2, 1, 1, 1, 1, 2, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0,
    14, 0, 2, 3, 255, 255, 255, 255, 255, 255, 255, 255, 1, 0, 0, 0,
    17, 0, 0, 1, 0, 0, 1, 0, 1, 1, 1, 1, 0, 0, 2, 1, 1, 0, 1,
    0, 0
};

typedef int (__attribute__((thiscall)) *ReadGameFile)(void*, const char*);
static ReadGameFile readGameFile;

static BOOL JoinPath(wchar_t path[MAX_PATH], const wchar_t *folder, const wchar_t *name) {
    return swprintf(path, MAX_PATH, L"%ls\\%ls", folder, name) >= 0;
}

static BOOL IsDirectory(const wchar_t *path) {
    DWORD attributes = GetFileAttributesW(path);
    return attributes != INVALID_FILE_ATTRIBUTES && (attributes & FILE_ATTRIBUTE_DIRECTORY);
}

static BOOL IsSaveFile(const wchar_t *name) {
    const wchar_t *extension = wcsrchr(name, L'.');
    return (extension && _wcsicmp(extension, L".SAV") == 0) ||
           _wcsicmp(name, L"APP_CFG.DAT") == 0 ||
           _wcsicmp(name, L"GAMEDATA.DAT") == 0 ||
           _wcsicmp(name, L"TEXT_LOG.DAT") == 0 ||
           _wcsicmp(name, L"SR.DAT") == 0;
}

static BOOL CopySaveFiles(const wchar_t *source, const wchar_t *destination) {
    if (!IsDirectory(source) || _wcsicmp(source, destination) == 0) return TRUE;

    wchar_t pattern[MAX_PATH];
    if (!JoinPath(pattern, source, L"*")) return FALSE;
    WIN32_FIND_DATAW entry;
    HANDLE find = FindFirstFileW(pattern, &entry);
    if (find == INVALID_HANDLE_VALUE) return GetLastError() == ERROR_FILE_NOT_FOUND;

    BOOL ok = TRUE;
    do {
        if ((entry.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) || !IsSaveFile(entry.cFileName)) continue;

        wchar_t from[MAX_PATH], to[MAX_PATH];
        if (!JoinPath(from, source, entry.cFileName) || !JoinPath(to, destination, entry.cFileName)) {
            ok = FALSE;
            break;
        }
        if (!CopyFileW(from, to, TRUE) && GetLastError() != ERROR_FILE_EXISTS) {
            ok = FALSE;
            break;
        }
    } while (FindNextFileW(find, &entry));
    if (ok && GetLastError() != ERROR_NO_MORE_FILES) ok = FALSE;
    FindClose(find);
    return ok;
}

static BOOL ReadConfig(const wchar_t *file, BYTE *data, DWORD *length, const char **legacyPath) {
    HANDLE input = CreateFileW(file, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING,
                               FILE_ATTRIBUTE_NORMAL, NULL);
    if (input == INVALID_HANDLE_VALUE) return FALSE;
    BOOL ok = ReadFile(input, data, 1024, length, NULL);
    CloseHandle(input);
    if (!ok) return FALSE;

    const unsigned minimum[] = {72, 14, 17};
    unsigned offset = 0;
    for (size_t i = 0; i < ARRAYSIZE(minimum); ++i) {
        if (offset + 2 > *length) return FALSE;
        unsigned size = data[offset] | (data[offset + 1] << 8);
        offset += size + 2;
        if (size < minimum[i] || size > minimum[i] || offset > *length) return FALSE;
    }
    if (offset + 2 > *length) return FALSE;
    unsigned size = data[offset] | (data[offset + 1] << 8);
    if (offset + 2 + size != *length || (size && data[*length - 1] != 0)) return FALSE;
    *legacyPath = size ? (const char *)(data + offset + 2) : NULL;
    return TRUE;
}

static BOOL CopyConfiguredSaves(const char *legacyPath, const wchar_t *destination) {
    if (!legacyPath) return TRUE;
    wchar_t source[MAX_PATH];
    const UINT encodings[] = {932, CP_ACP, 1251, 1252};
    for (size_t i = 0; i < ARRAYSIZE(encodings); ++i) {
        if (MultiByteToWideChar(encodings[i], MB_ERR_INVALID_CHARS, legacyPath, -1,
                                source, ARRAYSIZE(source)) &&
            ((source[0] && source[1] == L':' && (source[2] == L'\\' || source[2] == L'/')) ||
             (source[0] == L'\\' && source[1] == L'\\')) && IsDirectory(source)) {
            return CopySaveFiles(source, destination);
        }
    }
    return TRUE;
}

static BOOL ImportConfig(const wchar_t *source, const wchar_t *destination,
                         BYTE *settings, DWORD *settingsLength) {
    wchar_t path[MAX_PATH];
    if (!JoinPath(path, source, configName)) return FALSE;
    BYTE data[1024];
    DWORD length;
    const char *legacyPath;
    if (!ReadConfig(path, data, &length, &legacyPath)) return TRUE;
    if (!CopyConfiguredSaves(legacyPath, destination)) return FALSE;

    if (!*settingsLength) {
        // Keep the settings blocks and discard the obsolete directory field.
        *settingsLength = 2 + 72 + 2 + 14 + 2 + 17 + 2;
        memcpy(settings, data, *settingsLength - 2);
        settings[*settingsLength - 2] = 0;
        settings[*settingsLength - 1] = 0;
    }
    return TRUE;
}

static BOOL CreatePortableConfig(const wchar_t *folder, const wchar_t *path,
                                 const BYTE *data, DWORD length, BOOL replace) {
    wchar_t temporary[MAX_PATH];
    if (!GetTempFileNameW(folder, L"shf", 0, temporary)) return FALSE;
    HANDLE output = CreateFileW(temporary, GENERIC_WRITE, 0, NULL, TRUNCATE_EXISTING,
                                FILE_ATTRIBUTE_NORMAL, NULL);
    DWORD written;
    BOOL ok = output != INVALID_HANDLE_VALUE;
    if (ok) {
        ok = WriteFile(output, data, length, &written, NULL) && written == length;
        CloseHandle(output);
    }
    if (ok) ok = MoveFileExW(temporary, path, replace ? MOVEFILE_REPLACE_EXISTING : 0);
    DeleteFileW(temporary);
    return ok;
}

static BOOL PreparePortableSaves(void) {
    wchar_t root[MAX_PATH], destination[MAX_PATH], config[MAX_PATH];
    DWORD length = GetModuleFileNameW(NULL, root, ARRAYSIZE(root));
    if (!length || length >= ARRAYSIZE(root)) return FALSE;
    wchar_t *separator = wcsrchr(root, L'\\');
    if (!separator) return FALSE;
    *separator = 0;
    if (!JoinPath(destination, root, portableFolder) || !JoinPath(config, destination, configName)) {
        return FALSE;
    }
    if (!CreateDirectoryW(destination, NULL) && !IsDirectory(destination)) return FALSE;

    BYTE settings[1024];
    DWORD settingsLength;
    const char *legacyPath;
    if (ReadConfig(config, settings, &settingsLength, &legacyPath)) return TRUE;

    settingsLength = 0;
    if (!ImportConfig(root, destination, settings, &settingsLength) || !CopySaveFiles(root, destination)) {
        return FALSE;
    }
    const int oldLocations[] = {CSIDL_APPDATA, CSIDL_PERSONAL, CSIDL_COMMON_APPDATA};
    const wchar_t *oldFolderNames[] = {
        L"SHUFFLE！Essence＋ SaveData",
        L"SHUFFLEЃIEssenceЃ{ SaveData",
        L"SHUFFLE\u0081IEssence\u0081{ SaveData"
    };
    for (size_t i = 0; i < ARRAYSIZE(oldLocations); ++i) {
        wchar_t base[MAX_PATH];
        if (FAILED(SHGetFolderPathW(NULL, oldLocations[i], NULL, SHGFP_TYPE_CURRENT, base))) continue;
        for (size_t j = 0; j < ARRAYSIZE(oldFolderNames); ++j) {
            wchar_t source[MAX_PATH];
            if (!JoinPath(source, base, oldFolderNames[j]) || !IsDirectory(source)) continue;
            if (!ImportConfig(source, destination, settings, &settingsLength) ||
                !CopySaveFiles(source, destination)) return FALSE;
        }
    }

    // Preserve a damaged settings file before replacing it with a usable one.
    BOOL replace = GetFileAttributesW(config) != INVALID_FILE_ATTRIBUTES;
    if (replace) {
        wchar_t backup[MAX_PATH];
        if (!JoinPath(backup, destination, L"USER.CFG.bak") ||
            (!CopyFileW(config, backup, TRUE) && GetLastError() != ERROR_FILE_EXISTS)) return FALSE;
    }
    return CreatePortableConfig(destination, config, settingsLength ? settings : defaultConfig,
                                settingsLength ? settingsLength : sizeof(defaultConfig), replace);
}

static int __attribute__((fastcall)) ReadPortableConfig(void *reader, void *unused, const char *name) {
    (void)unused;
    (void)name;
    if (!PreparePortableSaves()) {
        MessageBoxW(NULL, L"Не удалось подготовить папку SAVEDATA рядом с SHFL_EP.EXE. "
                          L"Проверьте, доступна ли папка игры для записи.",
                    L"SHUFFLE！Essence＋", MB_OK | MB_ICONERROR);
        return 1;
    }
    return readGameFile(reader, portableConfig);
}

void InstallPortableSaves(HMODULE exe) {
    BYTE *base = (BYTE *)exe;
    const IMAGE_DOS_HEADER *dos = (const IMAGE_DOS_HEADER *)base;
    if (dos->e_magic != IMAGE_DOS_SIGNATURE) return;
    const IMAGE_NT_HEADERS *pe = (const IMAGE_NT_HEADERS *)(base + dos->e_lfanew);
    if (pe->Signature != IMAGE_NT_SIGNATURE || pe->OptionalHeader.SizeOfImage < 0x3ef50) return;

    // In SHFL_EP's startup routine, mode 1 constructs <exe directory>\SAVEDATA.
    BYTE *mode = base + 0x13101;
    static const BYTE originalMode[] = {
        0x8a, 0x83, 0x08, 0x0d, 0x00, 0x00, 0x84, 0xc0, 0x74, 0x10, 0x80, 0xbb, 0x09,
        0x0d, 0x00, 0x00, 0x01, 0x75, 0x07, 0xc6, 0x83, 0x09, 0x0d, 0x00, 0x00, 0x00
    };
    static const BYTE portableMode[] = {
        0xc6, 0x83, 0x09, 0x0d, 0x00, 0x00, 0x01, // mov byte ptr [ebx+0xd09], 1
        0xeb, 0x11                               // jmp to the mode read at RVA 0x1311b
    };
    BYTE *call = base + 0x13341;
    static const BYTE originalCall[] = {0xe8, 0xfa, 0xbb, 0x02, 0x00, 0x85, 0xc0, 0x74, 0x3f};
    if (memcmp(mode, originalMode, sizeof(originalMode)) || memcmp(call, originalCall, sizeof(originalCall))) return;

    DWORD protection;
    SIZE_T size = (SIZE_T)(call - mode) + 5;
    if (!VirtualProtect(mode, size, PAGE_EXECUTE_READWRITE, &protection)) return;
    readGameFile = (ReadGameFile)(base + 0x3ef40);
    uint32_t displacement = (uint32_t)(uintptr_t)ReadPortableConfig - (uint32_t)(uintptr_t)(call + 5);
    memcpy(call + 1, &displacement, sizeof(displacement));
    memcpy(mode, portableMode, sizeof(portableMode));
    FlushInstructionCache(GetCurrentProcess(), mode, size);
    VirtualProtect(mode, size, protection, &protection);
}
