// Entry points of the Svelte plugin for Notepad++: the plugin interface
// (menu, notifications) and the Lexilla interface that makes "Svelte" a
// language of its own. The exported names are listed in SvelteLexer.def.
#include <windows.h>

#include <cstring>
#include <string>

#include "ILexer.h"
#include "NppPlugin.h"
#include "StyleConfigs.h"
#include "SvelteLexer.h"
#include "Version.h"

struct SCNotification;

namespace {

// Notepad++ messages (Notepad_plus_msgs.h), by their documented numbers.
constexpr UINT kNppMsg = WM_USER + 1000;
constexpr UINT kNppmGetPluginsConfigDir = kNppMsg + 46;  // (int len, wchar_t *dir)
constexpr UINT kNppmIsDarkModeEnabled = kNppMsg + 107;   // () -> BOOL

constexpr const wchar_t *kStyleFileName = L"SvelteLexer.xml";

NppData g_nppData;

bool FileExists(const std::wstring &path) {
    const DWORD attributes = GetFileAttributesW(path.c_str());
    return attributes != INVALID_FILE_ATTRIBUTES && !(attributes & FILE_ATTRIBUTE_DIRECTORY);
}

// plugins\Config of the Notepad++ folder. Notepad++ looks there first.
std::wstring InstallConfigPath() {
    wchar_t exe[MAX_PATH] = {};
    if (!GetModuleFileNameW(nullptr, exe, MAX_PATH)) return L"";
    std::wstring dir(exe);
    dir.erase(dir.find_last_of(L"\\/") + 1);
    return dir + L"plugins\\Config\\" + kStyleFileName;
}

// The plugin settings folder Notepad++ reports (%APPDATA%\Notepad++\plugins\Config,
// or the Notepad++ folder of a portable copy). Notepad++ looks there second.
std::wstring UserConfigPath() {
    wchar_t dir[MAX_PATH] = {};
    SendMessageW(g_nppData.nppHandle, kNppmGetPluginsConfigDir, MAX_PATH, reinterpret_cast<LPARAM>(dir));
    if (!dir[0]) return L"";
    return std::wstring(dir) + L"\\" + kStyleFileName;
}

bool IsDarkMode() {
    return SendMessageW(g_nppData.nppHandle, kNppmIsDarkModeEnabled, 0, 0) != 0;
}

bool WriteStyleFile(const std::wstring &path, bool dark) {
    const std::wstring dir = path.substr(0, path.find_last_of(L"\\/"));
    CreateDirectoryW(dir.c_str(), nullptr);
    const char *content = dark ? svelte::kDarkStyleConfig : svelte::kLightStyleConfig;
    HANDLE file = CreateFileW(path.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (file == INVALID_HANDLE_VALUE) return false;
    const DWORD size = static_cast<DWORD>(std::strlen(content));
    DWORD written = 0;
    const BOOL ok = WriteFile(file, content, size, &written, nullptr);
    CloseHandle(file);
    return ok && written == size;
}

// Notepad++ loads the lexer only if plugins\Config\SvelteLexer.xml exists,
// and checks that right after setInfo(). Plugins Admin installs only the
// DLL, so the plugin writes the file on its first start, with the colors
// for the current mode. An existing file is never touched here: it may hold
// the user's own colors from the Style Configurator.
void EnsureStyleFile() {
    if (FileExists(InstallConfigPath())) return;
    const std::wstring user = UserConfigPath();
    if (user.empty() || FileExists(user)) return;
    WriteStyleFile(user, IsDarkMode());
}

// Menu: replaces the style file with the default colors of the current
// mode. Notepad++ does not switch the colors of plugin lexers with its theme
// (notepad-plus-plus issue #12190), so this is the way to follow a change
// between light and dark mode.
void ResetColors() {
    std::wstring path = InstallConfigPath();
    if (!FileExists(path)) path = UserConfigPath();
    if (path.empty()) return;
    const bool dark = IsDarkMode();
    const std::wstring question =
        std::wstring(L"Replace the Svelte colors with the default ") + (dark ? L"dark" : L"light") +
        L" colors?\n\nThis overwrites your own changes from the Style Configurator in\n" + path +
        L"\n\nNotepad++ reads the colors at startup: restart it afterwards.";
    if (MessageBoxW(g_nppData.nppHandle, question.c_str(), L"Svelte", MB_YESNO | MB_ICONQUESTION) != IDYES) return;
    if (!WriteStyleFile(path, dark)) {
        const std::wstring error = L"Could not write\n" + path +
                                   L"\n\nIf Notepad++ is installed under Program Files, start it once as "
                                   L"administrator for this, or delete the file and restart Notepad++.";
        MessageBoxW(g_nppData.nppHandle, error.c_str(), L"Svelte", MB_OK | MB_ICONWARNING);
    }
}

void ShowAbout() {
    MessageBoxW(g_nppData.nppHandle,
                L"Svelte " SVELTE_PLUGIN_VERSION_W L"\n\n"
                L"Syntax highlighting and folding for Svelte components (.svelte).\n\n"
                L"https://github.com/Razluhk/svelteplugin",
                L"Svelte", MB_OK | MB_ICONINFORMATION);
}

FuncItem g_funcItems[2];

} // namespace

BOOL APIENTRY DllMain(HINSTANCE, DWORD reason, LPVOID) {
    if (reason == DLL_PROCESS_ATTACH) {
        wcscpy_s(g_funcItems[0].itemName, L"Reset colors to the current mode...");
        g_funcItems[0].func = ResetColors;
        wcscpy_s(g_funcItems[1].itemName, L"About...");
        g_funcItems[1].func = ShowAbout;
    }
    return TRUE;
}

// Plugin interface (__cdecl)

extern "C" void setInfo(NppData data) {
    g_nppData = data;
    EnsureStyleFile();
}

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
