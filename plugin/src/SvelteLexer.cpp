// The Svelte lexer.
//
// Stage 1 of the plan (docs/ROADMAP.md): the lexer is registered and
// describes its styles, but Lex() still gives the whole range the Default
// style and Fold() sets no fold levels. The markup, script and style
// regions follow in the next stages.
#include "SvelteLexer.h"

#include <cstring>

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

    void SCI_METHOD Lex(Sci_PositionU startPos, Sci_Position lengthDoc, int,
                        Scintilla::IDocument *doc) override {
        doc->StartStyling(static_cast<Sci_Position>(startPos));
        doc->SetStyleFor(lengthDoc, static_cast<char>(Default));
    }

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
};

} // namespace

Scintilla::ILexer5 *CreateSvelteLexer() { return new SvelteLexer(); }

} // namespace svelte
