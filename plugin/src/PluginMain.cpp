// Entry points of the Svelte plugin for Notepad++: the plugin interface
// (menu, notifications) and the Lexilla interface that makes "Svelte" a
// language of its own. The exported names are listed in SvelteLexer.def.
#include <windows.h>

#include <cstring>

#include "ILexer.h"
#include "NppPlugin.h"
#include "SvelteLexer.h"
#include "Version.h"

struct SCNotification;

namespace {

NppData g_nppData;

void ShowAbout() {
    MessageBoxW(g_nppData.nppHandle,
                L"Svelte " SVELTE_PLUGIN_VERSION_W L"\n\n"
                L"Syntax highlighting and folding for Svelte components (.svelte).\n\n"
                L"https://github.com/Razluhk/svelteplugin",
                L"Svelte", MB_OK | MB_ICONINFORMATION);
}

FuncItem g_funcItems[1];

} // namespace

BOOL APIENTRY DllMain(HINSTANCE, DWORD reason, LPVOID) {
    if (reason == DLL_PROCESS_ATTACH) {
        wcscpy_s(g_funcItems[0].itemName, L"About...");
        g_funcItems[0].func = ShowAbout;
    }
    return TRUE;
}

// Plugin interface (__cdecl)

extern "C" void setInfo(NppData data) { g_nppData = data; }

extern "C" const wchar_t *getName() { return L"Svelte"; }

extern "C" FuncItem *getFuncsArray(int *count) {
    *count = static_cast<int>(sizeof(g_funcItems) / sizeof(g_funcItems[0]));
    return g_funcItems;
}

extern "C" void beNotified(SCNotification *) {}

extern "C" LRESULT messageProc(UINT, WPARAM, LPARAM) { return TRUE; }

extern "C" BOOL isUnicode() { return TRUE; }

// Lexilla interface (__stdcall, see LEXILLA_CALL in Lexilla.h)

extern "C" int __stdcall GetLexerCount() { return 1; }

extern "C" void __stdcall GetLexerName(unsigned int index, char *name, int bufLength) {
    if (!name || bufLength <= 0) return;
    name[0] = '\0';
    if (index == 0) strncpy_s(name, static_cast<size_t>(bufLength), svelte::kLexerName, _TRUNCATE);
}

extern "C" Scintilla::ILexer5 *__stdcall CreateLexer(const char *name) {
    if (name && std::strcmp(name, svelte::kLexerName) == 0) return svelte::CreateSvelteLexer();
    return nullptr;
}

using LexerFactory = Scintilla::ILexer5 *(*)();

extern "C" LexerFactory __stdcall GetLexerFactory(unsigned int index) {
    return index == 0 ? svelte::CreateSvelteLexer : nullptr;
}
