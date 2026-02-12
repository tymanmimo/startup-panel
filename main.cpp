#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif

#define UNICODE
#define _UNICODE

#include <windows.h>
#include <commctrl.h>
#include <commdlg.h>
#include <cpl.h>
#include <string>
#include <vector>
#include <shlobj.h>
#include <shlwapi.h>
#include <shellapi.h>

#pragma comment(lib, "comctl32.lib")
#pragma comment(lib, "shlwapi.lib")
#pragma comment(lib, "shell32.lib")
#pragma comment(lib, "comdlg32.lib")
#pragma comment(lib, "advapi32.lib")

#ifndef SHGFI_ICON
#define SHGFI_ICON 0x000000100
#endif
#ifndef SHGFI_SMALLICON
#define SHGFI_SMALLICON 0x000000001
#endif
#ifndef SHGFI_USEFILEATTRIBUTES
#define SHGFI_USEFILEATTRIBUTES 0x000000010
#endif

struct StartupItem
{
    wchar_t name[256];
    wchar_t command[1024];
    wchar_t type[64];
    bool isRegistry;
    HKEY rootKey;
    wchar_t subKey[256];
    wchar_t fullPath[MAX_PATH];
};

struct SortParams
{
    int columnIndex;
    bool ascending;
};

HWND hList, hBtnDel, hBtnRef, hBtnAdd;
HIMAGELIST hSmallIcons;
HFONT hFontMain;
HICON hAppIcon;
std::vector<StartupItem> items;
SortParams currentSort = {0, true};

void UpdateHeaderSortIcon();

int GetIconIndex(const wchar_t *command)
{
    wchar_t cleanPath[MAX_PATH];
    wcscpy(cleanPath, command);
    PathUnquoteSpacesW(cleanPath);

    SHFILEINFOW sfi = {0};
    if (SHGetFileInfoW(cleanPath, FILE_ATTRIBUTE_NORMAL, &sfi, sizeof(sfi),
                       (UINT)(SHGFI_ICON | SHGFI_SMALLICON | SHGFI_USEFILEATTRIBUTES)))
    {
        int index = ImageList_AddIcon(hSmallIcons, sfi.hIcon);
        DestroyIcon(sfi.hIcon);
        return index;
    }
    return -1;
}

int CALLBACK CompareItems(LPARAM lParam1, LPARAM lParam2, LPARAM lParamSort)
{
    SortParams *pSort = (SortParams *)lParamSort;
    const StartupItem &item1 = items[lParam1];
    const StartupItem &item2 = items[lParam2];
    int result = 0;

    switch (pSort->columnIndex)
    {
    case 0:
        result = _wcsicmp(item1.name, item2.name);
        break;
    case 1:
        result = _wcsicmp(item1.type, item2.type);
        break;
    case 2:
        result = _wcsicmp(item1.command, item2.command);
        break;
    }
    return pSort->ascending ? result : -result;
}

void UpdateHeaderSortIcon()
{
    HWND hHeader = ListView_GetHeader(hList);
    int count = Header_GetItemCount(hHeader);

    for (int i = 0; i < count; i++)
    {
        HDITEM hdi = {0};
        hdi.mask = HDI_FORMAT;
        Header_GetItem(hHeader, i, &hdi);

        hdi.fmt &= ~(HDF_SORTDOWN | HDF_SORTUP);

        if (i == currentSort.columnIndex)
        {
            hdi.fmt |= (currentSort.ascending ? HDF_SORTUP : HDF_SORTDOWN);
        }
        Header_SetItem(hHeader, i, &hdi);
    }
}

void AddToListView(const StartupItem &item)
{
    LVITEMW lvi = {0};
    lvi.mask = LVIF_TEXT | LVIF_IMAGE | LVIF_PARAM;
    lvi.iItem = ListView_GetItemCount(hList);
    lvi.pszText = (wchar_t *)item.name;
    lvi.iImage = GetIconIndex(item.command);
    lvi.lParam = (LPARAM)items.size();

    int iPos = (int)SendMessageW(hList, LVM_INSERTITEMW, 0, (LPARAM)&lvi);
    ListView_SetItemText(hList, iPos, 1, (wchar_t *)item.type);
    ListView_SetItemText(hList, iPos, 2, (wchar_t *)item.command);

    items.push_back(item);
}

void ScanRegistry(HKEY hKeyRoot, const wchar_t *subKey, const wchar_t *typeLabel)
{
    HKEY hKey;
    if (RegOpenKeyExW(hKeyRoot, subKey, 0, KEY_READ, &hKey) == ERROR_SUCCESS)
    {
        wchar_t name[256], data[1024];
        DWORD nSize = 256, dSize = 1024 * sizeof(wchar_t), index = 0;
        while (RegEnumValueW(hKey, index++, name, &nSize, NULL, NULL, (LPBYTE)data, &dSize) == ERROR_SUCCESS)
        {
            StartupItem item;
            wcscpy(item.name, name);
            wcscpy(item.command, data);
            wcscpy(item.type, typeLabel);
            item.isRegistry = true;
            item.rootKey = hKeyRoot;
            wcscpy(item.subKey, subKey);
            AddToListView(item);
            nSize = 256;
            dSize = 1024 * sizeof(wchar_t);
        }
        RegCloseKey(hKey);
    }
}

void ScanFolder(int csidl, const wchar_t *typeLabel)
{
    wchar_t folderPath[MAX_PATH];
    if (SHGetSpecialFolderPathW(NULL, folderPath, csidl, FALSE))
    {
        wchar_t searchPath[MAX_PATH];
        PathCombineW(searchPath, folderPath, L"*");
        WIN32_FIND_DATAW fd;
        HANDLE hFind = FindFirstFileW(searchPath, &fd);
        if (hFind != INVALID_HANDLE_VALUE)
        {
            do
            {
                if (!(fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY))
                {
                    StartupItem item;
                    wcscpy(item.name, fd.cFileName);
                    PathCombineW(item.fullPath, folderPath, fd.cFileName);
                    wcscpy(item.command, item.fullPath);
                    wcscpy(item.type, typeLabel);
                    item.isRegistry = false;
                    AddToListView(item);
                }
            } while (FindNextFileW(hFind, &fd));
            FindClose(hFind);
        }
    }
}

void RefreshAll()
{
    ListView_DeleteAllItems(hList);
    if (hSmallIcons)
        ImageList_RemoveAll(hSmallIcons);
    items.clear();
    ScanRegistry(HKEY_CURRENT_USER, L"Software\\Microsoft\\Windows\\CurrentVersion\\Run", L"HKCU Run");
    ScanRegistry(HKEY_LOCAL_MACHINE, L"Software\\Microsoft\\Windows\\CurrentVersion\\Run", L"HKLM Run");
    ScanFolder(CSIDL_STARTUP, L"User Folder");
    ScanFolder(CSIDL_COMMON_STARTUP, L"Common Folder");

    ListView_SortItems(hList, CompareItems, (LPARAM)&currentSort);
    UpdateHeaderSortIcon();
}

void AddNewItem(HWND hWnd)
{
    OPENFILENAMEW ofn = {0};
    wchar_t szFile[MAX_PATH] = {0};
    ofn.lStructSize = sizeof(ofn);
    ofn.hwndOwner = hWnd;
    ofn.lpstrFile = szFile;
    ofn.nMaxFile = MAX_PATH;
    ofn.lpstrFilter = L"Executable Files\0*.exe;*.bat;*.cmd\0All Files\0*.*\0";
    ofn.Flags = OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST;

    if (GetOpenFileNameW(&ofn))
    {
        HKEY hKey;
        if (RegOpenKeyExW(HKEY_CURRENT_USER, L"Software\\Microsoft\\Windows\\CurrentVersion\\Run", 0, KEY_WRITE, &hKey) == ERROR_SUCCESS)
        {
            wchar_t *name = PathFindFileNameW(szFile);
            RegSetValueExW(hKey, name, 0, REG_SZ, (BYTE *)szFile, (DWORD)(wcslen(szFile) + 1) * sizeof(wchar_t));
            RegCloseKey(hKey);
            RefreshAll();
        }
    }
}

void DeleteItem(HWND hWnd)
{
    int sel = ListView_GetNextItem(hList, -1, LVNI_SELECTED);
    if (sel == -1)
        return;

    LVITEM lvi = {0};
    lvi.iItem = sel;
    lvi.mask = LVIF_PARAM;
    ListView_GetItem(hList, &lvi);
    int vecIdx = (int)lvi.lParam;

    if (MessageBoxW(hWnd, L"Remove selected item from startup?", L"Confirmation", MB_YESNO | MB_ICONQUESTION) == IDYES)
    {
        if (items[vecIdx].isRegistry)
        {
            HKEY hKey;
            if (RegOpenKeyExW(items[vecIdx].rootKey, items[vecIdx].subKey, 0, KEY_WRITE, &hKey) == ERROR_SUCCESS)
            {
                RegDeleteValueW(hKey, items[vecIdx].name);
                RegCloseKey(hKey);
            }
        }
        else
        {
            DeleteFileW(items[vecIdx].fullPath);
        }
        RefreshAll();
    }
}

LRESULT CALLBACK WndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
    switch (msg)
    {
    case WM_CREATE:
    {
        hAppIcon = (HICON)LoadImage(GetModuleHandle(NULL), MAKEINTRESOURCE(100), IMAGE_ICON, 0, 0, LR_DEFAULTSIZE | LR_SHARED);
        if (!hAppIcon) {
            hAppIcon = LoadIcon(NULL, IDI_APPLICATION);
        }
        SendMessage(hWnd, WM_SETICON, ICON_BIG, (LPARAM)hAppIcon);
        SendMessage(hWnd, WM_SETICON, ICON_SMALL, (LPARAM)hAppIcon);


        hFontMain = CreateFontW(16, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE, DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_DONTCARE, L"Segoe UI");
        hSmallIcons = ImageList_Create(16, 16, ILC_COLOR32 | ILC_MASK, 10, 10);

        hList = CreateWindowExW(0, WC_LISTVIEWW, L"", WS_VISIBLE | WS_CHILD | LVS_REPORT | LVS_SHOWSELALWAYS, 0, 0, 0, 0, hWnd, NULL, NULL, NULL);
        SendMessageW(hList, LVM_SETEXTENDEDLISTVIEWSTYLE, 0, LVS_EX_FULLROWSELECT | LVS_EX_GRIDLINES | LVS_EX_DOUBLEBUFFER);
        ListView_SetImageList(hList, hSmallIcons, LVSIL_SMALL);
        SendMessage(hList, WM_SETFONT, (WPARAM)hFontMain, TRUE);

        LVCOLUMNW lvc = {0};
        lvc.mask = LVCF_TEXT | LVCF_WIDTH | LVCF_SUBITEM;

        lvc.iSubItem = 0;
        lvc.pszText = (wchar_t *)L"Application";
        lvc.cx = 200;
        ListView_InsertColumn(hList, 0, &lvc);

        lvc.iSubItem = 1;
        lvc.pszText = (wchar_t *)L"Type";
        lvc.cx = 120;
        ListView_InsertColumn(hList, 1, &lvc);

        lvc.iSubItem = 2;
        lvc.pszText = (wchar_t *)L"Command Line";
        lvc.cx = 400;
        ListView_InsertColumn(hList, 2, &lvc);

        hBtnDel = CreateWindowExW(0, L"BUTTON", L"Delete", WS_VISIBLE | WS_CHILD, 0, 0, 0, 0, hWnd, (HMENU)1, NULL, NULL);
        hBtnRef = CreateWindowExW(0, L"BUTTON", L"Refresh", WS_VISIBLE | WS_CHILD, 0, 0, 0, 0, hWnd, (HMENU)2, NULL, NULL);
        hBtnAdd = CreateWindowExW(0, L"BUTTON", L"Add New", WS_VISIBLE | WS_CHILD, 0, 0, 0, 0, hWnd, (HMENU)3, NULL, NULL);

        SendMessage(hBtnDel, WM_SETFONT, (WPARAM)hFontMain, TRUE);
        SendMessage(hBtnRef, WM_SETFONT, (WPARAM)hFontMain, TRUE);
        SendMessage(hBtnAdd, WM_SETFONT, (WPARAM)hFontMain, TRUE);

        RefreshAll();
        break;
    }

    case WM_NOTIFY:
    {
        LPNMHDR nmh = (LPNMHDR)lParam;
        if (nmh->hwndFrom == hList && nmh->code == LVN_COLUMNCLICK)
        {
            LPNMLISTVIEW nmlv = (LPNMLISTVIEW)lParam;

            if (currentSort.columnIndex == nmlv->iSubItem)
            {
                currentSort.ascending = !currentSort.ascending;
            }
            else
            {
                currentSort.columnIndex = nmlv->iSubItem;
                currentSort.ascending = true;
            }

            ListView_SortItems(hList, CompareItems, (LPARAM)&currentSort);
            UpdateHeaderSortIcon();
        }
        break;
    }

    case WM_SIZE:
    {
        int width = LOWORD(lParam), height = HIWORD(lParam);
        int pad = 10, bw = 110, bh = 32;
        int listH = height - bh - (pad * 3);
        MoveWindow(hList, pad, pad, width - (pad * 2), listH, TRUE);

        int col0 = ListView_GetColumnWidth(hList, 0);
        int col1 = ListView_GetColumnWidth(hList, 1);
        int remain = width - (pad * 2) - col0 - col1 - GetSystemMetrics(SM_CXVSCROLL);
        ListView_SetColumnWidth(hList, 2, (remain > 100) ? remain : 400);

        int btnY = height - bh - pad;
        MoveWindow(hBtnDel, pad, btnY, bw, bh, TRUE);
        MoveWindow(hBtnRef, pad + bw + 8, btnY, bw, bh, TRUE);
        MoveWindow(hBtnAdd, pad + (bw + 8) * 2, btnY, bw, bh, TRUE);
        break;
    }

    case WM_COMMAND:
        if (LOWORD(wParam) == 1)
            DeleteItem(hWnd);
        if (LOWORD(wParam) == 2)
            RefreshAll();
        if (LOWORD(wParam) == 3)
            AddNewItem(hWnd);
        break;

    case WM_DESTROY:
        if (hFontMain)
            DeleteObject(hFontMain);
        PostQuitMessage(0);
        break;

    default:
        return DefWindowProcW(hWnd, msg, wParam, lParam);
    }
    return 0;
}

void RunMainApp()
{
    INITCOMMONCONTROLSEX icex = {sizeof(icex), ICC_LISTVIEW_CLASSES};
    InitCommonControlsEx(&icex);

    WNDCLASSW wc = {0};
    wc.lpfnWndProc = WndProc;
    wc.hInstance = GetModuleHandle(NULL);
    wc.hCursor = LoadCursor(NULL, IDC_ARROW);
    wc.hbrBackground = (HBRUSH)(COLOR_BTNFACE + 1);
    wc.lpszClassName = L"ModernStartupMgrClass";
    RegisterClassW(&wc);

    CreateWindowExW(0, L"ModernStartupMgrClass", L"Startup Panel",
                    WS_OVERLAPPEDWINDOW | WS_VISIBLE, CW_USEDEFAULT, CW_USEDEFAULT, 850, 550, NULL, NULL, wc.hInstance, NULL);

    MSG msg;
    while (GetMessageW(&msg, NULL, 0, 0))
    {
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }
}

extern "C" __declspec(dllexport) LONG CALLBACK CPlApplet(HWND h, UINT m, LPARAM l1, LPARAM l2)
{
    if (m == CPL_DBLCLK)
        RunMainApp();
    return (m == CPL_INIT || m == CPL_GETCOUNT);
}

int WINAPI WinMain(HINSTANCE h, HINSTANCE p, LPSTR c, int s)
{
    RunMainApp();
    return 0;
}