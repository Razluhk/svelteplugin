// Style numbers of the Svelte lexer. They are part of the plugin's contract:
// plugins/Config/SvelteLexer.xml and the user's style settings refer to
// them by number, so never renumber an existing style, only add new ones.
#pragma once

namespace svelte {

enum Style : int {
    // Markup
    Default = 0,       // text between tags
    Tag = 1,           // <div, </div>, >, />, <Counter
    Attribute = 2,     // class, href, onclick
    Directive = 3,     // bind:, on:, use:, transition:, class:, style:, let:
    AttrValue = 4,     // "quoted value"
    HtmlComment = 5,   // <!-- ... -->
    Entity = 6,        // &amp;
    Block = 7,         // {#if, {:else, {/if, {@html, {@render
    ExprBrace = 8,     // { and } around an expression in markup
    SvelteTag = 9,     // svelte:head, svelte:window

    // <script> and expressions (JavaScript and TypeScript)
    JsDefault = 10,
    JsKeyword = 11,
    JsTypeKeyword = 12, // interface, type, enum, readonly, ...
    JsString = 13,
    JsTemplate = 14,
    JsNumber = 15,
    JsComment = 16,
    JsRegex = 17,
    JsOperator = 18,
    Rune = 19,          // $state, $derived.by, $props
    Store = 20,         // $count, $page.url

    // <style>
    CssDefault = 21,
    CssSelector = 22,
    CssProperty = 23,
    CssValue = 24,
    CssNumber = 25,     // 12px, 1.5rem, 50%
    CssComment = 26,
    CssString = 27,
    CssAtRule = 28,     // @media, @keyframes, :global
    CssPseudo = 29,     // :hover, ::before

    StyleCount = 30
};

} // namespace svelte
