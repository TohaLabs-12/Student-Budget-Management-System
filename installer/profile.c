/* This module is compiled only for the Windows distribution. */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <shlobj.h>
#include <wchar.h>

static int enterFolder(const wchar_t *name)
{
    if (!CreateDirectoryW(name, NULL) && GetLastError() != ERROR_ALREADY_EXISTS)
        return 0;
    return SetCurrentDirectoryW(name) != 0;
}

int prepareUserStorage(void)
{
    wchar_t root[MAX_PATH];
    if (SHGetFolderPathW(NULL, CSIDL_LOCAL_APPDATA | CSIDL_FLAG_CREATE,
                         NULL, SHGFP_TYPE_CURRENT, root) != S_OK ||
        !SetCurrentDirectoryW(root) || !enterFolder(L"StudentBudgetManager") ||
        !enterFolder(L"data") || !SetCurrentDirectoryW(L".."))
    {
        MessageBoxW(NULL, L"Cannot open your local data folder. Check your Windows profile permissions.",
                    L"Student Budget Manager", MB_ICONERROR);
        return 0;
    }
    /* Hold the file handle until process exit. Windows removes the lock
       automatically when the application closes. */
    HANDLE lock = CreateFileW(L"session.lock", GENERIC_WRITE, 0, NULL,
                              OPEN_ALWAYS, FILE_FLAG_DELETE_ON_CLOSE, NULL);
    if (lock == INVALID_HANDLE_VALUE)
    {
        MessageBoxW(NULL, L"Close any other copy of Student Budget Manager and check folder permissions.",
                    L"Student Budget Manager", MB_ICONWARNING);
        return 0;
    }
    return 1;
}
