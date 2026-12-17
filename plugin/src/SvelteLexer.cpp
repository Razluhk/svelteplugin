// The Svelte lexer.
//
// The lexer works line by line. Everything it needs to continue at the start
// of a line (the nesting of markup, tags, expressions, script and comments,
// and the fold level) is a State. States are interned per lexer instance and
// the line state of each line holds the id of the State at its end, so
// Scintilla can restart the lexer at any line start. If an id is unknown (a
// new lexer instance on a styled document), the lexer starts again at line 0.
//
// Stages (docs/ROADMAP.md): markup, Svelte blocks, expressions, the
// JavaScript/TypeScript of <script> and the CSS of <style> are lexed.
#include "SvelteLexer.h"

#include <algorithm>
#include <cstdint>
#include <cstring>
#include <map>
#include <string>
#include <vector>

#include "Scintilla.h"
#include "Styles.h"

namespace svelte {
namespace {

struct StyleInfo {
    const char *name;
    const char *tags;
    const char *description;
};

// Indexed by Style. Names match the WordsStyle names in SvelteLexer.xml.
constexpr StyleInfo kStyles[StyleCount] = {
    {"default", "default", "Text between tags"},
    {"tag", "markup tag", "Tag names and angle brackets"},
    {"attribute", "markup attribute", "Attribute names"},
    {"directive", "markup attribute svelte", "Directive prefixes such as bind: and on:"},
    {"attribute value", "markup literal string", "Quoted attribute values"},
    {"html comment", "markup comment", "<!-- comments -->"},
    {"entity", "markup literal", "Character references such as &amp;"},
    {"block", "svelte keyword", "Svelte blocks and special tags: {#if}, {:else}, {/if}, {@html}"},
    {"expression brace", "svelte operator", "Braces around an expression in the markup"},
    {"svelte element", "markup tag svelte", "Svelte elements such as svelte:head"},
    {"script default", "script default", "Identifiers and white space in script code"},
    {"script keyword", "script keyword", "JavaScript keywords"},
    {"script type keyword", "script keyword type", "TypeScript keywords"},
    {"script string", "script literal string", "Strings in quotes"},
    {"script template", "script literal string", "Template literals in backticks"},
    {"script number", "script literal numeric", "Numbers"},
    {"script comment", "script comment", "Line and block comments"},
    {"script regex", "script literal regex", "Regular expression literals"},
    {"script operator", "script operator", "Operators and punctuation"},
    {"rune", "script svelte keyword", "Runes such as $state and $derived.by"},
    {"store", "script svelte identifier", "Store references such as $count"},
    {"css default", "style default", "White space and other text in style code"},
    {"css selector", "style identifier", "Selectors"},
    {"css property", "style identifier", "Property names"},
    {"css value", "style literal", "Property values"},
    {"css number", "style literal numeric", "Numbers with their unit"},
    {"css comment", "style comment", "Comments"},
    {"css string", "style literal string", "Strings in quotes"},
    {"css at-rule", "style keyword", "At-rules such as @media, and :global"},
    {"css pseudo", "style identifier", "Pseudo classes and elements such as :hover"},
};

// ---------------------------------------------------------------- words

bool InList(const char *const *list, const std::string &word) {
    for (const char *const *p = list; *p; ++p) {
        if (word == *p) return true;
    }
    return false;
}

constexpr const char *kJsKeywords[] = {
    "as", "async", "await", "break", "case", "catch", "class", "const", "continue", "debugger",
    "default", "delete", "do", "else", "export", "extends", "false", "finally", "for", "from",
    "function", "if", "import", "in", "instanceof", "let", "new", "null", "of", "return", "static",
    "super", "switch", "this", "throw", "true", "try", "typeof", "undefined", "var", "void",
    "while", "with", "yield", nullptr};

constexpr const char *kTsKeywords[] = {
    "abstract", "any", "asserts", "bigint", "boolean", "declare", "enum", "implements", "infer",
    "interface", "is", "keyof", "namespace", "never", "number", "object", "override", "private",
    "protected", "public", "readonly", "satisfies", "string", "symbol", "type", "unique",
    "unknown", nullptr};

// After these keywords a "/" starts a regular expression.
constexpr const char *kRegexAfter[] = {
    "await", "case", "delete", "do", "else", "in", "instanceof", "new", "of", "return",
    "throw", "typeof", "void", "yield", nullptr};

constexpr const char *kRunes[] = {
    "$state", "$derived", "$effect", "$props", "$bindable", "$inspect", "$host", nullptr};

constexpr const char *kRuneMembers[] = {
    "raw", "snapshot", "eager", "by", "pre", "root", "tracking", "pending", "trace", "with", "id", nullptr};

constexpr const char *kDirectives[] = {
    "bind", "on", "use", "transition", "in", "out", "animate", "class", "style", "let", nullptr};

constexpr const char *kVoidElements[] = {
    "area", "base", "br", "col", "embed", "hr", "img", "input", "link", "meta", "param",
    "source", "track", "wbr", nullptr};

bool IsEol(char c) { return c == '\r' || c == '\n'; }
bool IsSpace(char c) { return c == ' ' || c == '\t' || c == '\f' || c == '\v' || IsEol(c); }
bool IsDigit(char c) { return c >= '0' && c <= '9'; }
bool IsAlpha(char c) { return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z'); }
bool IsHigh(char c) { return static_cast<unsigned char>(c) >= 0x80; }  // part of a UTF-8 sequence
bool IsIdentStart(char c) { return IsAlpha(c) || c == '_' || c == '$' || IsHigh(c); }
bool IsIdentChar(char c) { return IsIdentStart(c) || IsDigit(c); }
bool IsTagNameChar(char c) { return IsAlpha(c) || IsDigit(c) || c == '-' || c == '_' || c == '.' || c == ':'; }

std::string Lower(std::string s) {
    for (char &c : s) {
        if (c >= 'A' && c <= 'Z') c = static_cast<char>(c - 'A' + 'a');
    }
    return s;
}

// ---------------------------------------------------------------- state

enum class Ctx : uint8_t {
    Markup,        // text between tags; always the bottom frame
    Tag,           // inside <name ...>; data: kTag* flags
    AttrValue,     // inside a quoted attribute value; data: the quote character
    Comment,       // <!-- ... -->
    Expr,          // {expression} in the markup; data: kExprBlock | open braces inside
    Script,        // content of <script>; data: fold level inside the region
    Style,         // content of <style>; data: fold level inside the region
    Template,      // `template literal`
    TemplateExpr,  // ${...} in a template literal; data: open braces inside
    JsComment,     // /* block comment */ in script
    CssBlock,      // { ... } of a CSS rule; data: kCssValue while in a value
    CssPrelude,    // after an at-rule up to its "{" or ";"
    CssComment,    // /* comment */ in style
};

constexpr uint8_t kTagClosing = 1;
constexpr uint8_t kTagScript = 2;
constexpr uint8_t kTagStyle = 4;
constexpr uint8_t kTagVoid = 8;

constexpr uint8_t kCssValue = 1;

constexpr uint8_t kExprBlock = 0x80;
constexpr uint8_t kDepthMask = 0x7F;

constexpr int kMaxFrames = 16;

struct Frame {
    Ctx ctx = Ctx::Markup;
    uint8_t data = 0;
};

struct State {
    Frame frames[kMaxFrames] = {};
    int depth = 1;
    int level = 0;  // fold level above SC_FOLDLEVELBASE

    Frame &Top() { return frames[depth - 1]; }
    const Frame &Top() const { return frames[depth - 1]; }

    bool Has(Ctx ctx) const {
        for (int i = 0; i < depth; ++i) {
            if (frames[i].ctx == ctx) return true;
        }
        return false;
    }

    std::string Key() const {
        std::string key;
        key.reserve(static_cast<size_t>(depth) * 2 + 4);
        for (int i = 0; i < depth; ++i) {
            key += static_cast<char>(frames[i].ctx);
            key += static_cast<char>(frames[i].data);
        }
        key += '|';
        key += std::to_string(level);
        return key;
    }
};

// ---------------------------------------------------------------- line lexer

// Lexes one line (with its line end) from a State and leaves the State at the
// end of the line. levelMin is the lowest fold level reached on the line.
class LineLexer {
public:
    LineLexer(const std::string &text, State &state)
        : s_(text), n_(text.size()), st_(state), styles_(text.size(), static_cast<char>(Default)),
          levelMin_(state.level) {}

    void Run() {
        while (i_ < n_) {
            if (st_.Has(Ctx::Script) && AtCI("</script")) {
                LeaveRegion(Ctx::Script);
                OpenTag();
                continue;
            }
            if (st_.Has(Ctx::Style) && AtCI("</style")) {
                LeaveRegion(Ctx::Style);
                OpenTag();
                continue;
            }
            switch (st_.Top().ctx) {
            case Ctx::Markup: LexMarkup(); break;
            case Ctx::Tag: LexTag(); break;
            case Ctx::AttrValue: LexAttrValue(); break;
            case Ctx::Comment: LexComment(); break;
            case Ctx::Expr:
            case Ctx::Script:
            case Ctx::TemplateExpr: LexJs(); break;
            case Ctx::Template: LexTemplate(); break;
            case Ctx::JsComment: LexJsComment(); break;
            case Ctx::Style: LexCssSelector(); break;
            case Ctx::CssBlock: LexCssBlock(); break;
            case Ctx::CssPrelude: LexCssPrelude(); break;
            case Ctx::CssComment: LexCssComment(); break;
            }
        }
    }

    const char *Styles() const { return styles_.data(); }
    int LevelMin() const { return levelMin_; }

private:
    char Ch(size_t k = 0) const { return i_ + k < n_ ? s_[i_ + k] : '\0'; }

    bool At(const char *lit) const {
        const size_t len = std::strlen(lit);
        return i_ + len <= n_ && s_.compare(i_, len, lit) == 0;
    }

    bool AtCI(const char *lit) const {
        const size_t len = std::strlen(lit);
        if (i_ + len > n_) return false;
        for (size_t k = 0; k < len; ++k) {
            char c = s_[i_ + k];
            if (c >= 'A' && c <= 'Z') c = static_cast<char>(c - 'A' + 'a');
            if (c != lit[k]) return false;
        }
        return true;
    }

    // Styles len characters from the current position and moves past them.
    void Set(size_t len, Style style) {
        const size_t end = std::min(n_, i_ + std::max<size_t>(len, 1));
        std::fill(styles_.begin() + static_cast<std::ptrdiff_t>(i_), styles_.begin() + static_cast<std::ptrdiff_t>(end),
                  static_cast<char>(style));
        i_ = end;
    }

    void Push(Ctx ctx, uint8_t data = 0) {
        if (st_.depth < kMaxFrames) {
            st_.frames[st_.depth].ctx = ctx;
            st_.frames[st_.depth].data = data;
            ++st_.depth;
        }
    }

    void Pop() {
        if (st_.depth > 1) {
            st_.frames[st_.depth - 1] = Frame{};
            --st_.depth;
        }
    }

    void LevelUp() { ++st_.level; }

    void LevelDown() {
        if (st_.level > 0) --st_.level;
        levelMin_ = std::min(levelMin_, st_.level);
    }

    // Closes everything opened inside a <script> or <style> region and the
    // region itself, and restores the fold level of the region's start, so
    // unbalanced braces inside do not shift the folding of the markup.
    void LeaveRegion(Ctx region) {
        while (st_.depth > 1 && st_.Top().ctx != region) Pop();
        if (st_.Top().ctx != region) return;
        st_.level = st_.Top().data;
        levelMin_ = std::min(levelMin_, st_.level);
        Pop();
    }

    // ---- markup

    void LexMarkup() {
        const char c = Ch();
        if (c == '<') {
            if (At("<!--")) {
                Set(4, HtmlComment);
                Push(Ctx::Comment);
                LevelUp();
                return;
            }
            if (IsAlpha(Ch(1)) || (Ch(1) == '/' && IsAlpha(Ch(2)))) {
                OpenTag();
                return;
            }
        }
        if (c == '{') {
            OpenBrace();
            return;
        }
        if (c == '&') {
            const size_t len = EntityLength();
            if (len) {
                Set(len, Entity);
                return;
            }
        }
        Set(1, Default);
    }

    // Length of a character reference (&amp; &#123; &#x7B;) at the current
    // position, 0 if there is none.
    size_t EntityLength() const {
        size_t p = i_ + 1;
        if (p < n_ && s_[p] == '#') {
            ++p;
            const bool hex = p < n_ && (s_[p] == 'x' || s_[p] == 'X');
            if (hex) ++p;
            const size_t digits = p;
            while (p < n_ && (IsDigit(s_[p]) || (hex && std::strchr("abcdefABCDEF", s_[p]) && s_[p]))) ++p;
            if (p == digits) return 0;
        } else {
            const size_t name = p;
            while (p < n_ && (IsAlpha(s_[p]) || IsDigit(s_[p]))) ++p;
            if (p == name) return 0;
        }
        return (p < n_ && s_[p] == ';') ? p + 1 - i_ : 0;
    }

    // At "<name" or "</name".
    void OpenTag() {
        const bool closing = Ch(1) == '/';
        const size_t nameStart = i_ + (closing ? 2 : 1);
        size_t p = nameStart;
        while (p < n_ && IsTagNameChar(s_[p])) ++p;
        const std::string name = s_.substr(nameStart, p - nameStart);
        const std::string lower = Lower(name);

        uint8_t flags = closing ? kTagClosing : 0;
        if (lower == "script") flags |= kTagScript;
        else if (lower == "style") flags |= kTagStyle;
        else if (InList(kVoidElements, lower)) flags |= kTagVoid;

        Set(nameStart - i_, Tag);
        Set(p - nameStart, name.rfind("svelte:", 0) == 0 ? SvelteTag : Tag);
        // An element folds from the line of its name, so a tag over several
        // lines folds with it. "/>" takes the level back.
        if (!(flags & kTagVoid)) {
            if (closing) LevelDown();
            else LevelUp();
        }
        Push(Ctx::Tag, flags);
    }

    void LexTag() {
        const char c = Ch();
        const uint8_t flags = st_.Top().data;
        if (c == '>') {
            Set(1, Tag);
            Pop();
            if (!(flags & kTagClosing)) {
                if (flags & kTagScript) Push(Ctx::Script, static_cast<uint8_t>(std::min(st_.level, 255)));
                else if (flags & kTagStyle) Push(Ctx::Style, static_cast<uint8_t>(std::min(st_.level, 255)));
            }
            return;
        }
        if (c == '/' && Ch(1) == '>') {
            Set(2, Tag);
            Pop();
            if (!(flags & (kTagClosing | kTagVoid))) LevelDown();
            return;
        }
        if (c == '"' || c == '\'') {
            Set(1, AttrValue);
            Push(Ctx::AttrValue, static_cast<uint8_t>(c));
            return;
        }
        // Svelte 5.53 allows JavaScript comments between attributes: "//" up
        // to the end of the line and "/* ... */", also over several lines.
        if (c == '/' && Ch(1) == '/') {
            size_t p = i_;
            while (p < n_ && !IsEol(s_[p])) ++p;
            Set(p - i_, JsComment);
            return;
        }
        if (c == '/' && Ch(1) == '*') {
            Set(2, JsComment);
            Push(Ctx::JsComment);
            LevelUp();
            return;
        }
        if (c == '{') {
            Set(1, ExprBrace);
            Push(Ctx::Expr, 0);
            return;
        }
        if (c == '=') {
            Set(1, Default);
            // unquoted value: class=big
            size_t p = i_;
            while (p < n_ && !IsSpace(s_[p]) && !std::strchr("\"'{<>=`", s_[p])) {
                if (s_[p] == '/' && p + 1 < n_ && s_[p + 1] == '>') break;
                ++p;
            }
            if (p > i_) Set(p - i_, AttrValue);
            return;
        }
        if (IsSpace(c) || c == '/') {
            Set(1, Default);
            return;
        }
        size_t p = i_;
        while (p < n_ && !IsSpace(s_[p]) && !std::strchr("/>=\"'{", s_[p])) ++p;
        const std::string name = s_.substr(i_, p - i_);
        const size_t colon = name.find(':');
        if (colon != std::string::npos && colon > 0 && InList(kDirectives, name.substr(0, colon))) {
            Set(colon + 1, Directive);
            if (p > i_) Set(p - i_, Attribute);
        } else {
            Set(p - i_, Attribute);
        }
    }

    void LexAttrValue() {
        const char c = Ch();
        if (c == static_cast<char>(st_.Top().data)) {
            Set(1, AttrValue);
            Pop();
            return;
        }
        if (c == '{') {
            Set(1, ExprBrace);
            Push(Ctx::Expr, 0);
            return;
        }
        Set(1, AttrValue);
    }

    void LexComment() {
        if (At("-->")) {
            Set(3, HtmlComment);
            Pop();
            LevelDown();
            return;
        }
        Set(1, HtmlComment);
    }

    // At "{" in the markup: a Svelte block or special tag, or an expression.
    void OpenBrace() {
        const char kind = Ch(1);
        if (kind == '#' || kind == ':' || kind == '/' || kind == '@') {
            size_t p = i_ + 2;
            while (p < n_ && IsIdentChar(s_[p])) ++p;
            const std::string word = s_.substr(i_ + 2, p - i_ - 2);
            if (kind == ':' && word == "else") {
                size_t q = p;
                while (q < n_ && (s_[q] == ' ' || s_[q] == '\t')) ++q;
                if (s_.compare(q, 2, "if") == 0 && (q + 2 >= n_ || !IsIdentChar(s_[q + 2]))) p = q + 2;
            }
            if (kind == '#') {
                LevelUp();
            } else if (kind == '/') {
                LevelDown();
            } else if (kind == ':') {
                LevelDown();
                LevelUp();
            }
            Set(p - i_, Block);
            Push(Ctx::Expr, kExprBlock);
            regexOk_ = true;
            return;
        }
        Set(1, ExprBrace);
        Push(Ctx::Expr, 0);
        regexOk_ = true;
    }

    // ---- JavaScript and TypeScript

    void LexJs() {
        const char c = Ch();
        if (IsSpace(c)) {
            Set(1, JsDefault);
            return;
        }
        if (c == '/' && Ch(1) == '/') {
            size_t p = i_;
            const bool inScript = st_.Has(Ctx::Script);
            while (p < n_ && !IsEol(s_[p])) {
                if (inScript && s_[p] == '<' && p + 8 <= n_ && Lower(s_.substr(p, 8)) == "</script") break;
                ++p;
            }
            Set(p - i_, JsComment);
            return;
        }
        if (c == '/' && Ch(1) == '*') {
            Set(2, JsComment);
            Push(Ctx::JsComment);
            LevelUp();
            return;
        }
        if (c == '"' || c == '\'') {
            size_t p = i_ + 1;
            while (p < n_ && s_[p] != c && !IsEol(s_[p])) {
                p += (s_[p] == '\\' && p + 1 < n_ && !IsEol(s_[p + 1])) ? 2 : 1;
            }
            if (p < n_ && s_[p] == c) ++p;
            Set(p - i_, JsString);
            regexOk_ = false;
            return;
        }
        if (c == '`') {
            Set(1, JsTemplate);
            Push(Ctx::Template);
            return;
        }
        if (IsDigit(c) || (c == '.' && IsDigit(Ch(1)))) {
            Number();
            return;
        }
        if (IsIdentStart(c)) {
            Identifier();
            return;
        }
        if (c == '{') {
            Set(1, JsOperator);
            Frame &f = st_.Top();
            if ((f.ctx == Ctx::Expr || f.ctx == Ctx::TemplateExpr) && (f.data & kDepthMask) < kDepthMask) ++f.data;
            LevelUp();
            regexOk_ = true;
            return;
        }
        if (c == '}') {
            Frame &f = st_.Top();
            const bool nested = (f.ctx == Ctx::Expr || f.ctx == Ctx::TemplateExpr) && (f.data & kDepthMask) > 0;
            if (nested || f.ctx == Ctx::Script) {
                if (nested) --f.data;
                Set(1, JsOperator);
                LevelDown();
                regexOk_ = true;
                return;
            }
            if (f.ctx == Ctx::Expr) {
                Set(1, (f.data & kExprBlock) ? Block : ExprBrace);
            } else {
                Set(1, JsOperator);  // end of ${...}
            }
            Pop();
            regexOk_ = false;
            return;
        }
        if (c == '/' && regexOk_) {
            const size_t len = RegexLength();
            if (len) {
                Set(len, JsRegex);
                regexOk_ = false;
                return;
            }
        }
        Set(1, JsOperator);
        regexOk_ = !(c == ')' || c == ']');
    }

    // Length of a regular expression literal at the current "/", 0 if the
    // line has no closing "/".
    size_t RegexLength() const {
        size_t p = i_ + 1;
        bool inClass = false;
        while (p < n_ && !IsEol(s_[p])) {
            const char c = s_[p];
            if (c == '\\') {
                p += 2;
                continue;
            }
            if (c == '[') inClass = true;
            else if (c == ']') inClass = false;
            else if (c == '/' && !inClass) break;
            ++p;
        }
        if (p >= n_ || s_[p] != '/' || p == i_ + 1) return 0;
        ++p;
        while (p < n_ && IsAlpha(s_[p])) ++p;
        return p - i_;
    }

    void Number() {
        size_t p = i_;
        if (s_[p] == '0' && p + 1 < n_ && std::strchr("xXbBoO", s_[p + 1]) && s_[p + 1]) {
            p += 2;
            while (p < n_ && (IsDigit(s_[p]) || std::strchr("abcdefABCDEF_", s_[p])) && s_[p]) ++p;
        } else {
            while (p < n_ && (IsDigit(s_[p]) || s_[p] == '_')) ++p;
            if (p < n_ && s_[p] == '.') {
                ++p;
                while (p < n_ && (IsDigit(s_[p]) || s_[p] == '_')) ++p;
            }
            if (p < n_ && (s_[p] == 'e' || s_[p] == 'E')) {
                size_t q = p + 1;
                if (q < n_ && (s_[q] == '+' || s_[q] == '-')) ++q;
                if (q < n_ && IsDigit(s_[q])) {
                    p = q;
                    while (p < n_ && (IsDigit(s_[p]) || s_[p] == '_')) ++p;
                }
            }
        }
        if (p < n_ && s_[p] == 'n') ++p;
        Set(p - i_, JsNumber);
        regexOk_ = false;
    }

    // True if the identifier at the current position follows a "." of a
    // member access (obj.class), but not the spread "...".
    bool AfterDot() const {
        size_t p = i_;
        while (p > 0 && (s_[p - 1] == ' ' || s_[p - 1] == '\t')) --p;
        if (p == 0 || s_[p - 1] != '.') return false;
        if (p >= 2 && s_[p - 2] == '.') return p >= 3 && s_[p - 3] != '.';  // "?." / "a.." are rare; "..." is spread
        return true;
    }

    // True if the word ending at end is a property name or parameter in
    // front of ":" ({ class: 'x' }, { type?: string }, (type: string)),
    // where a keyword is just a name. "default:" stays a keyword.
    bool IsPropertyKey(size_t end, const std::string &word) const {
        if (word == "default" || word == "case") return false;
        size_t q = end;
        while (q < n_ && (s_[q] == ' ' || s_[q] == '\t')) ++q;
        if (q < n_ && s_[q] == '?') ++q;
        if (q >= n_ || s_[q] != ':' || (q + 1 < n_ && s_[q + 1] == ':')) return false;
        size_t p = i_;
        while (p > 0 && (s_[p - 1] == ' ' || s_[p - 1] == '\t')) --p;
        return p == 0 || s_[p - 1] == '{' || s_[p - 1] == ',' || s_[p - 1] == '(';
    }

    void Identifier() {
        size_t p = i_;
        while (p < n_ && IsIdentChar(s_[p])) ++p;
        const std::string word = s_.substr(i_, p - i_);
        const bool afterDot = AfterDot();
        regexOk_ = false;

        if (word.size() > 1 && word[0] == '$' && !afterDot) {
            if (InList(kRunes, word)) {
                if (p + 1 < n_ && s_[p] == '.' && IsIdentStart(s_[p + 1])) {
                    size_t q = p + 1;
                    while (q < n_ && IsIdentChar(s_[q])) ++q;
                    if (InList(kRuneMembers, s_.substr(p + 1, q - p - 1))) p = q;
                }
                Set(p - i_, Rune);
            } else {
                Set(p - i_, Store);
            }
            return;
        }
        if (!afterDot && IsPropertyKey(p, word)) {
            Set(p - i_, JsDefault);
            return;
        }
        if (!afterDot && InList(kJsKeywords, word)) {
            Set(p - i_, JsKeyword);
            regexOk_ = InList(kRegexAfter, word);
            return;
        }
        if (!afterDot && InList(kTsKeywords, word)) {
            Set(p - i_, JsTypeKeyword);
            return;
        }
        Set(p - i_, JsDefault);
    }

    void LexTemplate() {
        const char c = Ch();
        if (c == '`') {
            Set(1, JsTemplate);
            Pop();
            regexOk_ = false;
            return;
        }
        if (c == '\\') {
            Set(IsEol(Ch(1)) || Ch(1) == '\0' ? 1 : 2, JsTemplate);
            return;
        }
        if (c == '$' && Ch(1) == '{') {
            Set(2, JsOperator);
            Push(Ctx::TemplateExpr, 0);
            regexOk_ = true;
            return;
        }
        Set(1, JsTemplate);
    }

    void LexJsComment() {
        if (At("*/")) {
            Set(2, JsComment);
            Pop();
            LevelDown();
            return;
        }
        Set(1, JsComment);
    }

    // ---- CSS

    static bool IsCssNameStart(char c) { return IsAlpha(c) || c == '_' || IsHigh(c); }
    static bool IsCssIdentChar(char c) { return IsCssNameStart(c) || c == '-' || IsDigit(c); }

    // True if a name starts at p: "color", "-webkit-box", "--gap", but not
    // a lone "-".
    bool AtCssIdent(size_t p) const {
        if (p >= n_) return false;
        if (IsCssNameStart(s_[p])) return true;
        return s_[p] == '-' && p + 1 < n_ && (IsCssNameStart(s_[p + 1]) || s_[p + 1] == '-');
    }

    size_t CssIdentEnd(size_t p) const {
        while (p < n_ && IsCssIdentChar(s_[p])) ++p;
        return p;
    }

    // True if a number starts here: 12, .5, -3, +1.5
    bool AtCssNumber() const {
        const char c = Ch();
        if (IsDigit(c)) return true;
        if (c == '.') return IsDigit(Ch(1));
        if (c == '+' || c == '-') return IsDigit(Ch(1)) || (Ch(1) == '.' && IsDigit(Ch(2)));
        return false;
    }

    // A number with its unit or %: 12px, 1.5rem, 50%, -0.5turn
    void CssNumber() {
        size_t p = i_;
        if (s_[p] == '+' || s_[p] == '-') ++p;
        while (p < n_ && IsDigit(s_[p])) ++p;
        if (p + 1 < n_ && s_[p] == '.' && IsDigit(s_[p + 1])) {
            ++p;
            while (p < n_ && IsDigit(s_[p])) ++p;
        }
        if (p + 1 < n_ && (s_[p] == 'e' || s_[p] == 'E') && IsDigit(s_[p + 1])) {
            p += 2;
            while (p < n_ && IsDigit(s_[p])) ++p;
        }
        if (p < n_ && s_[p] == '%') {
            ++p;
        } else {
            while (p < n_ && IsAlpha(s_[p])) ++p;
        }
        Set(p - i_, Style::CssNumber);
    }

    void CssString() {
        const char quote = Ch();
        size_t p = i_ + 1;
        while (p < n_ && s_[p] != quote && !IsEol(s_[p])) {
            p += (s_[p] == '\\' && p + 1 < n_ && !IsEol(s_[p + 1])) ? 2 : 1;
        }
        if (p < n_ && s_[p] == quote) ++p;
        Set(p - i_, Style::CssString);
    }

    // Comments, strings and "{" are the same in every CSS context.
    bool CssCommon() {
        const char c = Ch();
        if (c == '/' && Ch(1) == '*') {
            Set(2, Style::CssComment);
            Push(Ctx::CssComment);
            LevelUp();
            return true;
        }
        if (c == '"' || c == '\'') {
            CssString();
            return true;
        }
        if (c == '{') {
            Set(1, Style::CssDefault);
            Push(Ctx::CssBlock, 0);
            LevelUp();
            return true;
        }
        return false;
    }

    // Selectors, at the top of <style> and for rules nested in a rule.
    void LexCssSelector() {
        if (CssCommon()) return;
        const char c = Ch();
        if (c == '@' && AtCssIdent(i_ + 1)) {
            Set(CssIdentEnd(i_ + 1) - i_, Style::CssAtRule);
            Push(Ctx::CssPrelude);
            return;
        }
        if (c == ':') {
            size_t p = i_ + 1;
            if (p < n_ && s_[p] == ':') ++p;
            const size_t end = CssIdentEnd(p);
            if (end == p) {
                Set(1, Style::CssDefault);
            } else {
                const bool global = end - p == 6 && s_.compare(p, 6, "global") == 0;
                Set(end - i_, global ? Style::CssAtRule : Style::CssPseudo);
            }
            return;
        }
        if ((c == '.' || c == '#') && AtCssIdent(i_ + 1)) {
            Set(CssIdentEnd(i_ + 1) - i_, Style::CssSelector);
            return;
        }
        if (AtCssIdent(i_)) {
            Set(CssIdentEnd(i_) - i_, Style::CssSelector);
            return;
        }
        if (c == '*' || c == '&') {
            Set(1, Style::CssSelector);
            return;
        }
        if (AtCssNumber()) {  // keyframe selectors: 0%, 50%
            CssNumber();
            return;
        }
        Set(1, Style::CssDefault);
    }

    // Inside { }: declarations, or rules nested in the rule.
    void LexCssBlock() {
        Frame &f = st_.Top();
        const char c = Ch();
        if (c == '}') {
            Set(1, Style::CssDefault);
            Pop();
            LevelDown();
            return;
        }
        if (f.data & kCssValue) {
            if (c == ';') {
                f.data = static_cast<uint8_t>(f.data & ~kCssValue);
                Set(1, Style::CssDefault);
                return;
            }
            LexCssValue();
            return;
        }
        if (IsSpace(c) || c == ';') {
            Set(1, Style::CssDefault);
            return;
        }
        if (AtCssIdent(i_) && IsCssProperty()) {
            Set(CssIdentEnd(i_) - i_, Style::CssProperty);
            while (i_ < n_ && (Ch() == ' ' || Ch() == '\t')) Set(1, Style::CssDefault);
            Set(1, Style::CssDefault);  // the ":"
            f.data = static_cast<uint8_t>(f.data | kCssValue);
            return;
        }
        LexCssSelector();
    }

    // At a name in a rule: a property if a ":" follows and the rest of the
    // line has no "{" before the next ";" or "}" (else it is a nested rule
    // such as a:hover { ... }).
    bool IsCssProperty() const {
        size_t p = CssIdentEnd(i_);
        while (p < n_ && (s_[p] == ' ' || s_[p] == '\t')) ++p;
        if (p >= n_ || s_[p] != ':') return false;
        for (size_t q = p + 1; q < n_ && !IsEol(s_[q]); ++q) {
            if (s_[q] == ';' || s_[q] == '}') return true;
            if (s_[q] == '{') return false;
        }
        return true;
    }

    void LexCssValue() {
        if (CssCommon()) return;
        const char c = Ch();
        if (AtCssNumber()) {
            CssNumber();
            return;
        }
        if (c == '#' && (IsAlpha(Ch(1)) || IsDigit(Ch(1)))) {  // #fff, #a0b1c2
            Set(CssIdentEnd(i_ + 1) - i_, Style::CssNumber);
            return;
        }
        if (c == '!' && IsAlpha(Ch(1))) {  // !important
            Set(CssIdentEnd(i_ + 1) - i_, Style::CssAtRule);
            return;
        }
        if (AtCssIdent(i_)) {
            CssValueName();
            return;
        }
        Set(1, Style::CssDefault);
    }

    // A name in a value or after an at-rule. url(...) without quotes may
    // hold "//" and ":", so its content is one string.
    void CssValueName() {
        const size_t end = CssIdentEnd(i_);
        if (end - i_ == 3 && Lower(s_.substr(i_, 3)) == "url" && end < n_ && s_[end] == '(') {
            size_t q = end + 1;
            while (q < n_ && (s_[q] == ' ' || s_[q] == '\t')) ++q;
            if (q < n_ && s_[q] != '"' && s_[q] != '\'' && s_[q] != ')') {
                Set(end + 1 - i_, Style::CssValue);
                size_t r = i_;
                while (r < n_ && s_[r] != ')' && !IsEol(s_[r])) ++r;
                if (r > i_) Set(r - i_, Style::CssString);
                return;
            }
        }
        Set(end - i_, Style::CssValue);
    }

    // After an at-rule: @media (max-width: 600px) {, @import 'x';
    void LexCssPrelude() {
        const char c = Ch();
        if (c == '{') {
            Pop();
            CssCommon();
            return;
        }
        if (c == ';') {
            Set(1, Style::CssDefault);
            Pop();
            return;
        }
        if (CssCommon()) return;
        if (AtCssNumber()) {
            CssNumber();
            return;
        }
        if (AtCssIdent(i_)) {
            CssValueName();
            return;
        }
        Set(1, Style::CssDefault);
    }

    void LexCssComment() {
        if (At("*/")) {
            Set(2, Style::CssComment);
            Pop();
            LevelDown();
            return;
        }
        Set(1, Style::CssComment);
    }


    const std::string &s_;
    const size_t n_;
    State &st_;
    std::vector<char> styles_;
    size_t i_ = 0;
    int levelMin_;
    bool regexOk_ = true;
};

// ---------------------------------------------------------------- ILexer5

class SvelteLexer final : public Scintilla::ILexer5 {
public:
    int SCI_METHOD Version() const override { return Scintilla::lvRelease5; }
    void SCI_METHOD Release() override { delete this; }

    const char *SCI_METHOD PropertyNames() override { return ""; }
    int SCI_METHOD PropertyType(const char *) override { return SC_TYPE_BOOLEAN; }
    const char *SCI_METHOD DescribeProperty(const char *) override { return ""; }
    Sci_Position SCI_METHOD PropertySet(const char *, const char *) override { return -1; }
    const char *SCI_METHOD PropertyGet(const char *) override { return ""; }

    const char *SCI_METHOD DescribeWordListSets() override { return ""; }
    Sci_Position SCI_METHOD WordListSet(int, const char *) override { return -1; }

    // Styles whole lines, from the line that contains startPos to the line
    // that contains the last position of the range, and sets their fold
    // levels and line states.
    void SCI_METHOD Lex(Sci_PositionU startPos, Sci_Position lengthDoc, int,
                        Scintilla::IDocument *doc) override {
        const Sci_Position docLength = doc->Length();
        if (docLength == 0) return;
        const Sci_Position start = static_cast<Sci_Position>(startPos);
        const Sci_Position end = std::min(docLength, start + std::max<Sci_Position>(lengthDoc, 1));
        Sci_Position line = doc->LineFromPosition(start);
        const Sci_Position lastLine = doc->LineFromPosition(end - 1);

        State state;
        if (line > 0) {
            const int id = doc->GetLineState(line - 1);
            if (id >= 1 && static_cast<size_t>(id) <= states_.size()) {
                state = states_[static_cast<size_t>(id) - 1];
            } else {
                line = 0;
            }
        }

        std::string text;
        for (; line <= lastLine; ++line) {
            const Sci_Position lineStart = doc->LineStart(line);
            const Sci_Position lineEnd = std::min(docLength, doc->LineStart(line + 1));
            if (lineEnd <= lineStart) break;
            text.resize(static_cast<size_t>(lineEnd - lineStart));
            doc->GetCharRange(&text[0], lineStart, lineEnd - lineStart);

            LineLexer lexer(text, state);
            lexer.Run();
            doc->StartStyling(lineStart);
            doc->SetStyles(lineEnd - lineStart, lexer.Styles());

            int level = (SC_FOLDLEVELBASE + lexer.LevelMin()) & SC_FOLDLEVELNUMBERMASK;
            if (state.level > lexer.LevelMin()) level |= SC_FOLDLEVELHEADERFLAG;
            doc->SetLevel(line, level);
            doc->SetLineState(line, Intern(state));
        }
    }

    // Lex() sets the fold levels.
    void SCI_METHOD Fold(Sci_PositionU, Sci_Position, int, Scintilla::IDocument *) override {}

    void *SCI_METHOD PrivateCall(int, void *) override { return nullptr; }
    int SCI_METHOD LineEndTypesSupported() override { return SC_LINE_END_TYPE_DEFAULT; }

    int SCI_METHOD AllocateSubStyles(int, int) override { return -1; }
    int SCI_METHOD SubStylesStart(int) override { return -1; }
    int SCI_METHOD SubStylesLength(int) override { return 0; }
    int SCI_METHOD StyleFromSubStyle(int subStyle) override { return subStyle; }
    int SCI_METHOD PrimaryStyleFromStyle(int style) override { return style; }
    void SCI_METHOD FreeSubStyles() override {}
    void SCI_METHOD SetIdentifiers(int, const char *) override {}
    int SCI_METHOD DistanceToSecondaryStyles() override { return 0; }
    const char *SCI_METHOD GetSubStyleBases() override { return ""; }

    int SCI_METHOD NamedStyles() override { return StyleCount; }
    const char *SCI_METHOD NameOfStyle(int style) override {
        return InRange(style) ? kStyles[style].name : "";
    }
    const char *SCI_METHOD TagsOfStyle(int style) override {
        return InRange(style) ? kStyles[style].tags : "";
    }
    const char *SCI_METHOD DescriptionOfStyle(int style) override {
        return InRange(style) ? kStyles[style].description : "";
    }

    const char *SCI_METHOD GetName() override { return kLexerName; }
    // SCLEX_CONTAINER (0) from Lexilla's SciLexer.h: an external lexer has
    // no number of its own.
    int SCI_METHOD GetIdentifier() override { return 0; }

private:
    static bool InRange(int style) { return style >= 0 && style < StyleCount; }

    // Returns the id (1-based) of a State, adding it if it is new.
    int Intern(const State &state) {
        const std::string key = state.Key();
        const auto found = ids_.find(key);
        if (found != ids_.end()) return found->second;
        states_.push_back(state);
        const int id = static_cast<int>(states_.size());
        ids_.emplace(key, id);
        return id;
    }

    std::map<std::string, int> ids_;
    std::vector<State> states_;
};

} // namespace

Scintilla::ILexer5 *CreateSvelteLexer() { return new SvelteLexer(); }

} // namespace svelte
