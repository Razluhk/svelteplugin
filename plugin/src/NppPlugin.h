// Declarations of the Notepad++ plugin interface that this plugin uses.
//
// Written from the documented binary interface
// (https://npp-user-manual.org/docs/plugin-communication/) instead of
// including Notepad++'s own PluginInterface.h, so the plugin can keep the
// MIT license. Layouts and calling conventions must match Notepad++.
#pragma once

#include <windows.h>

struct NppData {
    HWND nppHandle = nullptr;
    HWND scintillaMainHandle = nullptr;
    HWND scintillaSecondHandle = nullptr;
};

using PluginCommand = void(__cdecl *)();

struct ShortcutKey {
    bool isCtrl = false;
    bool isAlt = false;
    bool isShift = false;
    UCHAR key = 0;
};

constexpr int kMenuItemSize = 64;

struct FuncItem {
    wchar_t itemName[kMenuItemSize] = {};
    PluginCommand func = nullptr;
    int cmdId = 0;
    bool init2Check = false;
    ShortcutKey *shortcut = nullptr;
};
