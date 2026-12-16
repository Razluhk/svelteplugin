// lexdump: loads SvelteLexer.dll the way Notepad++ does, lexes and folds a
// file and prints one line of style runs per source line.
//
//   lexdump --dll <SvelteLexer.dll> <file>                  print the result
//   lexdump --dll <SvelteLexer.dll> --write <expected> <file> write it
//   lexdump --dll <SvelteLexer.dll> --check <expected> <file> compare, exit 1 on a difference
//   lexdump --dll <SvelteLexer.dll> --config <SvelteLexer.xml>  check a style file against the lexer
//
// Besides the full run it lexes again from the start of every line, with the
// style of the character before as the initial style, the way Scintilla
// restarts after an edit. Every restart has to give the same styles and fold
// levels as the full run.
#include <windows.h>

#include <cstdio>
#include <cstring>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>

#include "ILexer.h"
#include "Lexilla.h"
#include "Scintilla.h"

namespace {

class Document final : public Scintilla::IDocument {
public:
    explicit Document(std::string text) : text_(std::move(text)) {
        lineStarts_.push_back(0);
        for (size_t i = 0; i < text_.size(); ++i) {
            if (text_[i] == '\n') lineStarts_.push_back(static_cast<Sci_Position>(i + 1));
        }
        styles_.assign(text_.size(), 0);
        levels_.assign(lineStarts_.size(), SC_FOLDLEVELBASE);
        lineStates_.assign(lineStarts_.size(), 0);
    }

    const std::string &Text() const { return text_; }
    std::vector<char> &Styles() { return styles_; }
    std::vector<int> &Levels() { return levels_; }
    std::vector<int> &LineStates() { return lineStates_; }
    Sci_Position LineCount() const { return static_cast<Sci_Position>(lineStarts_.size()); }

    int SCI_METHOD Version() const override { return Scintilla::dvRelease4; }
    void SCI_METHOD SetErrorStatus(int) override {}
    Sci_Position SCI_METHOD Length() const override { return static_cast<Sci_Position>(text_.size()); }
    void SCI_METHOD GetCharRange(char *buffer, Sci_Position position, Sci_Position length) const override {
        for (Sci_Position i = 0; i < length; ++i) {
            const Sci_Position p = position + i;
            buffer[i] = (p >= 0 && p < Length()) ? text_[static_cast<size_t>(p)] : '\0';
        }
    }
    char SCI_METHOD StyleAt(Sci_Position position) const override {
        return (position >= 0 && position < Length()) ? styles_[static_cast<size_t>(position)] : 0;
    }
    Sci_Position SCI_METHOD LineFromPosition(Sci_Position position) const override {
        Sci_Position line = 0;
        while (line + 1 < LineCount() && lineStarts_[static_cast<size_t>(line + 1)] <= position) ++line;
        return line;
    }
    Sci_Position SCI_METHOD LineStart(Sci_Position line) const override {
        if (line <= 0) return 0;
        if (line >= LineCount()) return Length();
        return lineStarts_[static_cast<size_t>(line)];
    }
    int SCI_METHOD GetLevel(Sci_Position line) const override {
        return InLines(line) ? levels_[static_cast<size_t>(line)] : SC_FOLDLEVELBASE;
    }
    int SCI_METHOD SetLevel(Sci_Position line, int level) override {
        if (!InLines(line)) return SC_FOLDLEVELBASE;
        const int previous = levels_[static_cast<size_t>(line)];
        levels_[static_cast<size_t>(line)] = level;
        return previous;
    }
    int SCI_METHOD GetLineState(Sci_Position line) const override {
        return InLines(line) ? lineStates_[static_cast<size_t>(line)] : 0;
    }
    int SCI_METHOD SetLineState(Sci_Position line, int state) override {
        if (!InLines(line)) return 0;
        const int previous = lineStates_[static_cast<size_t>(line)];
        lineStates_[static_cast<size_t>(line)] = state;
        return previous;
    }
    void SCI_METHOD StartStyling(Sci_Position position) override { stylingPos_ = position; }
    bool SCI_METHOD SetStyleFor(Sci_Position length, char style) override {
        if (length < 0 || stylingPos_ + length > Length()) {
            ++errors_;
            return false;
        }
        for (Sci_Position i = 0; i < length; ++i) styles_[static_cast<size_t>(stylingPos_ + i)] = style;
        stylingPos_ += length;
        return true;
    }
    bool SCI_METHOD SetStyles(Sci_Position length, const char *styles) override {
        if (length < 0 || stylingPos_ + length > Length()) {
            ++errors_;
            return false;
        }
        for (Sci_Position i = 0; i < length; ++i) styles_[static_cast<size_t>(stylingPos_ + i)] = styles[i];
        stylingPos_ += length;
        return true;
    }
    void SCI_METHOD DecorationSetCurrentIndicator(int) override {}
    void SCI_METHOD DecorationFillRange(Sci_Position, int, Sci_Position) override {}
    void SCI_METHOD ChangeLexerState(Sci_Position, Sci_Position) override {}
    int SCI_METHOD CodePage() const override { return SC_CP_UTF8; }
    bool SCI_METHOD IsDBCSLeadByte(char) const override { return false; }
    const char *SCI_METHOD BufferPointer() override { return text_.c_str(); }
    int SCI_METHOD GetLineIndentation(Sci_Position line) override {
        int indent = 0;
        for (Sci_Position p = LineStart(line); p < Length(); ++p) {
            const char c = text_[static_cast<size_t>(p)];
            if (c == ' ') ++indent;
            else if (c == '\t') indent = (indent / 4 + 1) * 4;
            else break;
        }
        return indent;
    }
    Sci_Position SCI_METHOD LineEnd(Sci_Position line) const override {
        Sci_Position end = LineStart(line + 1);
        if (line + 1 < LineCount()) --end;  // before the \n
        if (end > LineStart(line) && end - 1 < Length() && text_[static_cast<size_t>(end - 1)] == '\r') --end;
        return end;
    }
    Sci_Position SCI_METHOD GetRelativePosition(Sci_Position start, Sci_Position offset) const override {
        const Sci_Position p = start + offset;
        return (p < 0 || p > Length()) ? -1 : p;
    }
    int SCI_METHOD GetCharacterAndWidth(Sci_Position position, Sci_Position *width) const override {
        if (width) *width = 1;
        return (position >= 0 && position < Length()) ? static_cast<unsigned char>(text_[static_cast<size_t>(position)]) : 0;
    }

    int Errors() const { return errors_; }

private:
    bool InLines(Sci_Position line) const { return line >= 0 && line < LineCount(); }

    std::string text_;
    std::vector<Sci_Position> lineStarts_;
    std::vector<char> styles_;
    std::vector<int> levels_;
    std::vector<int> lineStates_;
    Sci_Position stylingPos_ = 0;
    int errors_ = 0;
};

struct Exports {
    Lexilla::GetLexerCountFn getLexerCount = nullptr;
    Lexilla::GetLexerNameFn getLexerName = nullptr;
    Lexilla::CreateLexerFn createLexer = nullptr;
};

std::string ReadFile(const char *path) {
    std::ifstream in(path, std::ios::binary);
    std::ostringstream out;
    out << in.rdbuf();
    return out.str();
}

std::string Normalize(std::string s) {
    std::string out;
    out.reserve(s.size());
    for (char c : s) {
        if (c != '\r') out += c;
    }
    return out;
}

std::string Quote(const std::string &s) {
    std::string out = "\"";
    for (char c : s) {
        if (c == '"' || c == '\\') { out += '\\'; out += c; }
        else if (c == '\t') out += "\\t";
        else out += c;
    }
    return out + "\"";
}

// One line per source line: number, fold level (H = header, W = blank),
// then the style runs.
std::string Dump(Document &doc, Scintilla::ILexer5 *lexer) {
    std::ostringstream out;
    const std::string &text = doc.Text();
    for (Sci_Position line = 0; line < doc.LineCount(); ++line) {
        const Sci_Position start = doc.LineStart(line);
        const Sci_Position end = doc.LineEnd(line);
        if (start >= doc.Length() && line > 0) break;
        const int level = doc.GetLevel(line);
        char head[48];
        std::snprintf(head, sizeof(head), "%zd %03X%s%s |", static_cast<size_t>(line + 1),
                      level & SC_FOLDLEVELNUMBERMASK, (level & SC_FOLDLEVELHEADERFLAG) ? "H" : "",
                      (level & SC_FOLDLEVELWHITEFLAG) ? "W" : "");
        out << head;
        Sci_Position p = start;
        while (p < end) {
            const char style = doc.Styles()[static_cast<size_t>(p)];
            Sci_Position q = p;
            while (q < end && doc.Styles()[static_cast<size_t>(q)] == style) ++q;
            out << ' ' << lexer->NameOfStyle(style) << Quote(text.substr(static_cast<size_t>(p), static_cast<size_t>(q - p)));
            p = q;
        }
        out << '\n';
    }
    return out.str();
}

void RunAll(Document &doc, Scintilla::ILexer5 *lexer, Sci_PositionU start, int initStyle) {
    const Sci_Position length = doc.Length() - static_cast<Sci_Position>(start);
    lexer->Lex(start, length, initStyle, &doc);
    lexer->Fold(start, length, initStyle, &doc);
}

int Fail(const char *message) {
    std::fprintf(stderr, "lexdump: %s\n", message);
    return 1;
}

} // namespace

int main(int argc, char **argv) {
    const char *dllPath = nullptr;
    const char *expectedPath = nullptr;
    const char *inputPath = nullptr;
    const char *configPath = nullptr;
    bool write = false;
    for (int i = 1; i < argc; ++i) {
        if (std::strcmp(argv[i], "--dll") == 0 && i + 1 < argc) dllPath = argv[++i];
        else if (std::strcmp(argv[i], "--check") == 0 && i + 1 < argc) expectedPath = argv[++i];
        else if (std::strcmp(argv[i], "--config") == 0 && i + 1 < argc) configPath = argv[++i];
        else if (std::strcmp(argv[i], "--write") == 0 && i + 1 < argc) { expectedPath = argv[++i]; write = true; }
        else inputPath = argv[i];
    }
    if (!dllPath || (!inputPath && !configPath)) return Fail("usage: lexdump --dll <dll> [--check|--write <expected>] <file>");

    HMODULE dll = LoadLibraryA(dllPath);
    if (!dll) return Fail("cannot load the DLL");
    for (const char *name : {"setInfo", "getName", "getFuncsArray", "beNotified", "messageProc", "isUnicode"}) {
        if (!GetProcAddress(dll, name)) {
            std::fprintf(stderr, "lexdump: plugin export missing: %s\n", name);
            return 1;
        }
    }
    Exports ex;
    ex.getLexerCount = reinterpret_cast<Lexilla::GetLexerCountFn>(GetProcAddress(dll, LEXILLA_GETLEXERCOUNT));
    ex.getLexerName = reinterpret_cast<Lexilla::GetLexerNameFn>(GetProcAddress(dll, LEXILLA_GETLEXERNAME));
    ex.createLexer = reinterpret_cast<Lexilla::CreateLexerFn>(GetProcAddress(dll, LEXILLA_CREATELEXER));
    if (!ex.getLexerCount || !ex.getLexerName || !ex.createLexer) return Fail("Lexilla export missing");
    if (ex.getLexerCount() != 1) return Fail("GetLexerCount is not 1");
    char lexerName[64] = {};
    ex.getLexerName(0, lexerName, sizeof(lexerName));
    if (std::strcmp(lexerName, "Svelte") != 0) return Fail("GetLexerName(0) is not Svelte");
    if (ex.createLexer("NotSvelte") != nullptr) return Fail("CreateLexer accepts an unknown name");

    auto *lexer = static_cast<Scintilla::ILexer5 *>(ex.createLexer("Svelte"));
    if (!lexer) return Fail("CreateLexer(\"Svelte\") returned null");
    if (lexer->Version() != Scintilla::lvRelease5) return Fail("lexer is not an ILexer5");

    if (configPath) {
        // Every style of the lexer once, by number and name, with both colors.
        const std::string config = ReadFile(configPath);
        int found = 0;
        for (size_t pos = config.find("<WordsStyle "); pos != std::string::npos;
             pos = config.find("<WordsStyle ", pos + 1)) {
            const size_t end = config.find("/>", pos);
            const std::string row = config.substr(pos, end - pos);
            const std::string expected = std::string("name=\"") + lexer->NameOfStyle(found) + "\" styleID=\"" +
                                         std::to_string(found) + "\"";
            if (row.find(expected) == std::string::npos || row.find("fgColor=\"") == std::string::npos ||
                row.find("bgColor=\"") == std::string::npos) {
                std::fprintf(stderr, "lexdump: %s: style %d should be %s with fgColor and bgColor\n", configPath, found,
                             expected.c_str());
                return 1;
            }
            ++found;
        }
        if (found != lexer->NamedStyles()) {
            std::fprintf(stderr, "lexdump: %s has %d styles, the lexer %d\n", configPath, found, lexer->NamedStyles());
            return 1;
        }
        std::printf("ok: %s\n", configPath);
        lexer->Release();
        return 0;
    }

    Document full(ReadFile(inputPath));
    RunAll(full, lexer, 0, 0);
    if (full.Errors()) return Fail("the lexer styled past the end of the document");
    const std::string dump = Dump(full, lexer);

    // Restart at every line and compare with the full run: once with the same
    // lexer instance (it knows the line states) and once with a new instance
    // (it does not, and has to start over at line 1).
    for (Sci_Position line = 1; line < full.LineCount(); ++line) {
        const Sci_Position start = full.LineStart(line);
        if (start >= full.Length()) break;
        for (int fresh = 0; fresh < 2; ++fresh) {
            Document part(full.Text());
            part.Styles().assign(full.Styles().begin(), full.Styles().begin() + start);
            part.Styles().resize(full.Styles().size(), 0);
            for (Sci_Position l = 0; l < line; ++l) {
                part.Levels()[static_cast<size_t>(l)] = full.Levels()[static_cast<size_t>(l)];
                part.LineStates()[static_cast<size_t>(l)] = full.LineStates()[static_cast<size_t>(l)];
            }
            auto *restarted = fresh ? static_cast<Scintilla::ILexer5 *>(ex.createLexer("Svelte")) : lexer;
            RunAll(part, restarted, static_cast<Sci_PositionU>(start), full.Styles()[static_cast<size_t>(start - 1)]);
            if (fresh) restarted->Release();
            if (part.Errors() || part.Styles() != full.Styles() || part.Levels() != full.Levels()) {
                std::fprintf(stderr,
                             "lexdump: restart at line %zd (%s lexer) gives other styles or fold levels than the full run\n",
                             static_cast<size_t>(line + 1), fresh ? "new" : "same");
                return 1;
            }
        }
    }
    lexer->Release();

    if (!expectedPath) {
        std::fwrite(dump.data(), 1, dump.size(), stdout);
        return 0;
    }
    if (write) {
        std::ofstream(expectedPath, std::ios::binary) << dump;
        std::printf("written: %s\n", expectedPath);
        return 0;
    }
    const std::string expected = Normalize(ReadFile(expectedPath));
    if (expected == dump) {
        std::printf("ok: %s\n", inputPath);
        return 0;
    }
    std::istringstream a(expected), b(dump);
    std::string la, lb;
    for (int n = 1;; ++n) {
        const bool ha = static_cast<bool>(std::getline(a, la));
        const bool hb = static_cast<bool>(std::getline(b, lb));
        if (!ha && !hb) break;
        if (la != lb || ha != hb) {
            std::fprintf(stderr, "lexdump: %s differs at output line %d\n  expected: %s\n  got:      %s\n", inputPath, n,
                         ha ? la.c_str() : "(end)", hb ? lb.c_str() : "(end)");
            break;
        }
    }
    return 1;
}
