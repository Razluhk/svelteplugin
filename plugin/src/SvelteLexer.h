// The Svelte lexer, an implementation of Scintilla's ILexer5.
#pragma once

#include "ILexer.h"

namespace svelte {

inline constexpr const char *kLexerName = "Svelte";

// Creates a lexer instance. Notepad++ owns it and calls Release().
Scintilla::ILexer5 *CreateSvelteLexer();

} // namespace svelte
