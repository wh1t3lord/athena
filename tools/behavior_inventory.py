#!/usr/bin/env python3
"""Curated non-property behavior inventory with normative references."""


def behavior_records(inventory):
    records = []
    css_pub = {module["id"]: module["publication"] for module in inventory["css"]}
    html_pub = {profile["id"]: profile["publication"] for profile in inventory["html"]}

    def add(family, module, feature, behavior, reference, probe, status="IMPLEMENTING"):
        records.append({
            "family": family, "module": module, "feature": feature,
            "behavior": behavior, "reference": reference,
            "status": status, "probe": probe,
        })

    def css(module, feature, behavior, anchor, probe, status="IMPLEMENTING"):
        add("CSS3", module, feature, behavior, css_pub[module] + "#" + anchor, probe, status)

    tokens = (
        "ident", "function", "at-keyword", "hash", "string", "bad-string", "url",
        "bad-url", "delim", "number", "percentage", "dimension", "unicode-range",
        "whitespace", "CDO", "CDC", "colon", "semicolon", "comma", "left-bracket",
        "right-bracket", "left-paren", "right-paren", "left-brace", "right-brace",
        "comment", "EOF",
    )
    for token in tokens:
        css("CSS_SYNTAX_3", "token-" + token.lower(),
            "Consume the {} token with its normative codepoint and error rules".format(token),
            "tokenizer-definitions", "#target { color: red; }")
    for feature, behavior in (
        ("parse-stylesheet", "Parse a stylesheet into ordered rules with error recovery"),
        ("parse-rule", "Parse one rule without accepting trailing garbage"),
        ("parse-declaration", "Parse a declaration including important and custom values"),
        ("parse-component-values", "Parse nested component values and preserve token boundaries"),
        ("error-recovery", "Recover at rule, block, and declaration boundaries without loops"),
    ):
        css("CSS_SYNTAX_3", feature, behavior, "parse-grammar", "#target { color: red; }")

    for module, feature, behavior, anchor, probe in (
        ("CSS_CONDITIONAL_3", "at-supports", "Evaluate supports conditions and nested groups", "at-supports", "@supports (display: block) { #target { display: block; } }"),
        ("CSS_CONDITIONAL_3", "at-media", "Evaluate media rules in conditional groups", "at-media", "@media screen { #target { display: block; } }"),
        ("CSS_CONDITIONAL_3", "cssom-condition-rules", "Expose conditional rule objects through the CSSOM", "cssom", ""),
        ("CSS_NAMESPACES_3", "at-namespace", "Declare default and prefixed namespace URIs", "at-namespace", "@namespace url(http://www.w3.org/1999/xhtml);"),
        ("CSS_NAMESPACES_3", "namespace-prefix", "Resolve qualified element names and prefixes", "namespace-prefix", "svg|rect { fill: red; }"),
        ("CSS_NAMESPACES_3", "namespace-attributes", "Resolve namespaced attributes and universal namespaces", "namespace-attributes", "*|id { color: red; }"),
        ("CSS_NAMESPACES_3", "namespace-cssom", "Reflect namespace rules through CSSOM objects", "cssom", ""),
    ):
        css(module, feature, behavior, anchor, probe)

    for descriptor in (
        "system", "symbols", "additive-symbols", "negative", "prefix", "suffix",
        "range", "pad", "fallback", "speak-as",
    ):
        css("CSS_COUNTER_STYLES_3", "descriptor-" + descriptor,
            "Apply the @counter-style {} descriptor including defaults and invalid values".format(descriptor),
            "counter-style-" + descriptor,
            "@counter-style athena { system: numeric; symbols: '0' '1'; }")
    css("CSS_COUNTER_STYLES_3", "at-counter-style", "Register and resolve named counter styles", "at-counter-style", "@counter-style athena { system: numeric; symbols: '0' '1'; }")
    css("CSS_COUNTER_STYLES_3", "counter-representation", "Generate negative, bounded, padded and fallback counter representations", "counter-style-algorithm", "#target::before { content: counter(item); }")
    predefined = (
        "decimal", "decimal-leading-zero", "arabic-indic", "armenian", "upper-armenian",
        "lower-armenian", "bengali", "cambodian", "khmer", "cjk-decimal", "devanagari",
        "georgian", "gujarati", "gurmukhi", "hebrew", "kannada", "lao", "malayalam",
        "mongolian", "myanmar", "oriya", "persian", "lower-roman", "upper-roman",
        "tamil", "telugu", "thai", "tibetan", "lower-alpha", "lower-latin",
        "upper-alpha", "upper-latin", "lower-greek", "hiragana", "hiragana-iroha",
        "katakana", "katakana-iroha", "disc", "circle", "square", "disclosure-open",
        "disclosure-closed", "cjk-earthly-branch", "cjk-heavenly-stem", "japanese",
        "japanese-formal", "japanese-informal", "korean-hangul", "korean-hangul-formal",
        "korean-hanja", "korean-hanja-formal", "korean-hanja-informal", "simp-chinese",
        "simp-chinese-formal", "simp-chinese-informal", "trad-chinese",
        "trad-chinese-formal", "trad-chinese-informal", "cjk-ideographic",
    )
    for style in predefined:
        css("CSS_COUNTER_STYLES_3", "predefined-" + style,
            "Generate the predefined {} counter style across its range and fallback".format(style),
            "predefined-counter-styles", "#target::before { content: counter(item, %s); }" % style)

    for name, behavior, anchor in (
        ("font-face-interface", "Construct and inspect FontFace objects", "font-face-interface"),
        ("font-face-load", "Load a FontFace and observe promise settlement", "font-face-interface-load"),
        ("font-face-status", "Track FontFace status and loaded state", "font-face-interface-status"),
        ("font-face-set-interface", "Store and enumerate FontFace objects in FontFaceSet", "font-face-set-interface"),
        ("font-face-set-add-delete", "Add, delete and clear font faces", "font-face-set-interface"),
        ("font-face-set-check", "Check whether requested fonts are available", "font-face-set-interface-check"),
        ("font-face-set-load", "Load a font set selection and observe completion", "font-face-set-interface-load"),
        ("font-face-set-ready", "Resolve the ready promise after layout and loading", "font-face-set-interface-ready"),
        ("font-face-loading-events", "Dispatch loading, loadingdone and loadingerror events", "font-face-events"),
        ("font-face-source-parsing", "Parse FontFace source and descriptor dictionaries", "font-face-interface"),
    ):
        css("CSS_FONT_LOADING_3", name, behavior, anchor, "", "N/A:scripting-stage-12.6")

    for unit, anchor in (
        ("cm", "absolute-lengths"), ("mm", "absolute-lengths"), ("q", "absolute-lengths"),
        ("in", "absolute-lengths"), ("pt", "absolute-lengths"), ("pc", "absolute-lengths"),
        ("px", "absolute-lengths"), ("em", "font-relative-lengths"),
        ("ex", "font-relative-lengths"), ("ch", "font-relative-lengths"),
        ("rem", "font-relative-lengths"), ("vw", "viewport-relative-lengths"),
        ("vh", "viewport-relative-lengths"), ("vmin", "viewport-relative-lengths"),
        ("vmax", "viewport-relative-lengths"), ("deg", "angle-units"),
        ("grad", "angle-units"), ("rad", "angle-units"), ("turn", "angle-units"),
        ("s", "duration-units"), ("ms", "duration-units"), ("hz", "frequency-units"),
        ("khz", "frequency-units"), ("dpi", "resolution-units"),
        ("dpcm", "resolution-units"), ("dppx", "resolution-units"),
    ):
        css("CSS_VALUES_3", "unit-" + unit,
            "Resolve the {} unit with normative conversion and range behavior".format(unit),
            anchor, "#target { width: 1%s; }" % unit)
    for feature, behavior, anchor, probe in (
        ("calc", "Evaluate calc sums, products, nesting and type checking", "calc", "#target { width: calc(100% - 16px); }"),
        ("keyword-initial", "Reset a property to its initial value", "common-keywords", "#target { color: initial; }"),
        ("keyword-inherit", "Use the parent computed value", "common-keywords", "#target { color: inherit; }"),
        ("keyword-unset", "Apply inherited-or-initial behavior", "common-keywords", "#target { color: unset; }"),
    ):
        css("CSS_VALUES_3", feature, behavior, anchor, probe)
    for feature in ("attr", "toggle"):
        css("CSS_VALUES_3", feature + "-removed",
            "Track the function removed from the pinned Level 3 revision", "changes", "",
            "N/A:removed-from-css-values3")

    for media_type in ("all", "screen", "print", "speech"):
        css("MEDIAQUERIES_3", "media-type-" + media_type,
            "Evaluate the {} media type and its deprecation or applicability rules".format(media_type),
            "media-types", "@media %s { #target { display: block; } }" % media_type)
    for feature in (
        "width", "height", "device-width", "device-height", "orientation", "aspect-ratio",
        "device-aspect-ratio", "color", "color-index", "monochrome", "resolution", "scan", "grid",
    ):
        css("MEDIAQUERIES_3", "media-feature-" + feature,
            "Evaluate the {} media feature including min/max prefixes and discrete values".format(feature),
            "media-features", "@media (%s) { #target { display: block; } }" % feature)
    for feature, probe in (
        ("media-and", "@media screen and (width: 640px) { #target { display: block; } }"),
        ("media-not", "@media not screen { #target { display: block; } }"),
        ("media-only", "@media only screen { #target { display: block; } }"),
        ("media-comma", "@media screen, print { #target { display: block; } }"),
        ("media-evaluation-order", "@media (width: 640px) { #target { display: block; } }"),
    ):
        css("MEDIAQUERIES_3", feature, "Evaluate media query grammar and boolean ordering for " + feature, "media-queries", probe)

    for name, behavior, anchor, probe in (
        ("link", "Match unvisited links", "link-pseudo", "#target:link { color: red; }"),
        ("visited", "Match visited links with privacy restrictions", "visited-pseudo", "#target:visited { color: red; }"),
        ("hover", "Match hover state", "hover-pseudo", "#target:hover { color: red; }"),
        ("active", "Match active state", "active-pseudo", "#target:active { color: red; }"),
        ("focus", "Match focus state", "focus-pseudo", "#target:focus { color: red; }"),
        ("target", "Match the document target element", "target-pseudo", "#target:target { color: red; }"),
        ("enabled", "Match enabled form controls", "enabled-pseudo", "#target:enabled { color: red; }"),
        ("disabled", "Match disabled form controls", "disabled-pseudo", "#target:disabled { color: red; }"),
        ("checked", "Match checked and selected controls", "checked-pseudo", "#target:checked { color: red; }"),
        ("indeterminate", "Match indeterminate controls and progress", "indeterminate-pseudo", "#target:indeterminate { color: red; }"),
        ("root", "Match the root element", "root-pseudo", ":root { color: red; }"),
        ("nth-child", "Evaluate nth-child An+B expressions", "nth-child-pseudo", "#target:nth-child(2n+1) { color: red; }"),
        ("nth-last-child", "Evaluate nth-last-child An+B expressions", "nth-last-child-pseudo", "#target:nth-last-child(2) { color: red; }"),
        ("nth-of-type", "Evaluate nth-of-type filtering", "nth-of-type-pseudo", "#target:nth-of-type(1) { color: red; }"),
        ("nth-last-of-type", "Evaluate nth-last-of-type filtering", "nth-last-of-type-pseudo", "#target:nth-last-of-type(1) { color: red; }"),
        ("first-child", "Match the first child", "first-child-pseudo", "#target:first-child { color: red; }"),
        ("last-child", "Match the last child", "last-child-pseudo", "#target:last-child { color: red; }"),
        ("first-of-type", "Match the first sibling of a type", "first-of-type-pseudo", "#target:first-of-type { color: red; }"),
        ("last-of-type", "Match the last sibling of a type", "last-of-type-pseudo", "#target:last-of-type { color: red; }"),
        ("only-child", "Match an only child", "only-child-pseudo", "#target:only-child { color: red; }"),
        ("only-of-type", "Match an only sibling of a type", "only-of-type-pseudo", "#target:only-of-type { color: red; }"),
        ("empty", "Match elements without children or text", "empty-pseudo", "#target:empty { color: red; }"),
        ("not", "Evaluate negation with simple selectors", "negation-pseudo", "#target:not(.disabled) { color: red; }"),
        ("lang", "Match language inheritance and wildcard language tags", "lang-pseudo", "#target:lang(en) { color: red; }"),
        ("first-line", "Apply first-line pseudo-element restrictions", "first-line-pseudo", "#target::first-line { color: red; }"),
        ("first-letter", "Apply first-letter pseudo-element restrictions", "first-letter-pseudo", "#target::first-letter { color: red; }"),
        ("before", "Generate and style the before pseudo-element", "before-pseudo", "#target::before { content: 'A'; }"),
        ("after", "Generate and style the after pseudo-element", "after-pseudo", "#target::after { content: 'B'; }"),
        ("attribute-presence", "Match attribute presence", "attribute-selectors", "#target[id] { color: red; }"),
        ("attribute-equals", "Match exact attribute values", "attribute-selectors", "#target[id='target'] { color: red; }"),
        ("attribute-includes", "Match whitespace-separated attribute values", "attribute-selectors", "#target[class~='item'] { color: red; }"),
        ("attribute-dash", "Match hyphen-separated language values", "attribute-selectors", "#target[lang|='en'] { color: red; }"),
        ("attribute-prefix", "Match attribute prefixes", "attribute-selectors", "#target[id^='tar'] { color: red; }"),
        ("attribute-suffix", "Match attribute suffixes", "attribute-selectors", "#target[id$='get'] { color: red; }"),
        ("attribute-substring", "Match attribute substrings", "attribute-selectors", "#target[id*='arg'] { color: red; }"),
        ("descendant-combinator", "Match descendant ordering", "combinators", "body #target { color: red; }"),
        ("child-combinator", "Match direct children", "combinators", "body > #target { color: red; }"),
        ("adjacent-combinator", "Match adjacent siblings", "combinators", "#before + #target { color: red; }"),
        ("general-combinator", "Match following siblings", "combinators", "#before ~ #target { color: red; }"),
        ("universal-selector", "Match universal selectors and namespaces", "universal-selector", "* { color: red; }"),
        ("type-selector", "Match element type names", "type-selector", "div { color: red; }"),
        ("grouping", "Apply a declaration to every selector in a group", "grouping", "#before, #target { color: red; }"),
        ("specificity", "Compute selector specificity without affecting source order", "specificity", "#target.item { color: red; }"),
    ):
        css("SELECTORS_3", "selector-" + name, behavior, anchor, probe)

    for feature, probe in (
        ("linear-keyword", "#target { animation-timing-function: linear; }"),
        ("ease-keyword", "#target { animation-timing-function: ease; }"),
        ("ease-in-keyword", "#target { animation-timing-function: ease-in; }"),
        ("ease-out-keyword", "#target { animation-timing-function: ease-out; }"),
        ("ease-in-out-keyword", "#target { animation-timing-function: ease-in-out; }"),
        ("cubic-bezier-function", "#target { animation-timing-function: cubic-bezier(0.1, 0.2, 0.3, 1); }"),
        ("step-start-keyword", "#target { animation-timing-function: step-start; }"),
        ("step-end-keyword", "#target { animation-timing-function: step-end; }"),
        ("steps-function", "#target { animation-timing-function: steps(4, end); }"),
    ):
        css("CSS_EASING_1", feature, feature.replace("-", " ") + " timing behavior", "easing-functions", probe)

    for module, feature, reason, anchor in (
        ("CSS_BLOCK_3", "module-placeholder", "superseded-by-css2-chapters-8-10", "block-layout"),
        ("CSS_CONTAIN_3", "module-placeholder", "features-moved-to-css-contain2-and-css-conditional5", "contain-3"),
        ("CSS_GRID_POSITIONING_3", "superseded-grid-model", "superseded-by-css-grid-1", "grid-positioning"),
        ("CSS_PAGINATION_TEMPLATES_3", "historical-reference", "superseded-historical-reference-only", "paginated-templates"),
        ("CSS_LINE_GRID_3", "historical-reference", "superseded-historical-reference-only", "line-grid"),
    ):
        css(module, feature, "Track the superseded or placeholder module without duplicating its successor", anchor, "", "N/A:" + reason)
    css("CSS_FLOATS_3", "float-layout-notes", "Align float behavior with CSS2.1 and the pinned Level 3 notes", "floats", "#target { float: left; }")

    for family, module, feature, behavior, anchor, probe in (
        ("CSS1", "CSS_1", "cascade-important", "Resolve important declarations and origin order", "cascade", "#target { color: red !important; }"),
        ("CSS1", "CSS_1", "selector-class-id", "Match class and ID selectors", "selector", "#target.item { color: red; }"),
        ("CSS1", "CSS_1", "pseudo-line-letter", "Apply first-line and first-letter restrictions", "pseudo-elements", "#target::first-line { color: red; }"),
        ("CSS1", "CSS_1", "anchor-pseudo", "Match link, visited and active anchor states", "anchor-pseudo", "#target:active { color: red; }"),
        ("CSS1", "CSS_1", "at-import", "Import and order external style sheets", "at-import", "@import url('other.css');"),
        ("CSS1", "CSS_1", "at-media", "Evaluate CSS1 media-specific rules", "at-media", "@media screen { #target { display: block; } }"),
    ):
        add(family, module, feature, behavior, css_pub[module] + "#" + anchor, probe)
    for module, family in (("CSS_2_0", "CSS2.0"), ("CSS_2_1", "CSS2.1")):
        for feature, behavior, anchor, probe in (
            ("cascade-important", "Resolve author, user and important origin ordering", "cascade", "#target { color: red !important; }"),
            ("selector-combinators", "Match descendant, child and adjacent selectors", "selector", "body > #target { color: red; }"),
            ("attribute-selectors", "Match presence, exact, includes and dash attribute selectors", "attribute-selectors", "#target[id] { color: red; }"),
            ("generated-content", "Generate before and after content", "generate", "#target::before { content: 'A'; }"),
            ("counters", "Increment, reset and render nested counters", "counters", "#target { counter-increment: item; }"),
            ("quotes", "Resolve quote pairs and nesting", "quotes", "#target { quotes: '<' '>'; }"),
            ("float-position", "Resolve float clearance and positioned stacking", "float-position", "#target { float: left; position: relative; }"),
            ("at-import", "Import and order external style sheets", "at-import", "@import url('other.css');"),
            ("at-media", "Evaluate media-dependent style rules", "at-media", "@media screen { #target { display: block; } }"),
            ("at-page", "Apply named page rules and page margins", "at-page", "@page { margin: 1cm; }"),
            ("aural-media", "Evaluate the profile's aural or speech behavior", "aural", "@media aural { #target { volume: 50; } }"),
        ):
            add(family, module, feature, behavior, css_pub[module] + "#" + anchor, probe)

    for profile_id, publication in html_pub.items():
        family = "XHTML" if profile_id.startswith("XHTML") else profile_id.replace("_ORACLE", "")
        for feature, behavior, anchor, probe in (
            ("document-parsing", "Construct the document according to this profile's grammar and error rules", "document-parsing", "<html><head></head><body>Athena</body></html>"),
            ("dom-tree", "Expose linear document order and parent-child relationships", "dom-tree", "<div id='target'><span>Athena</span></div>"),
            ("encoding", "Decode and validate the profile's text encoding", "encoding", "<meta charset='utf-8'><p>Athena</p>"),
            ("navigation", "Resolve document navigation and resource references", "navigation", "<a href='next.html'>Next</a>"),
        ):
            add(family, profile_id, feature, behavior, publication + "#" + anchor, probe)
        if profile_id.startswith("XHTML"):
            for feature, behavior in (
                ("xml-well-formedness", "Reject non-well-formed XML markup"),
                ("xml-namespaces", "Resolve XHTML and foreign namespaces"),
                ("xml-error-handling", "Stop XML processing on normative fatal errors"),
            ):
                add(family, profile_id, feature, behavior, publication + "#" + feature, "<html xmlns='http://www.w3.org/1999/xhtml'><head></head><body></body></html>")
        if profile_id.startswith("HTML_5") or profile_id == "WHATWG_HTML_ORACLE":
            for feature, behavior, status in (
                ("html-tokenization", "Consume HTML tokens, character references and raw text states", "IMPLEMENTING"),
                ("tree-construction", "Apply insertion modes, adoption agency and foster parenting", "IMPLEMENTING"),
                ("fragment-parsing", "Parse HTML fragments with a context element", "IMPLEMENTING"),
                ("form-validation", "Apply form submission, constraints and control state", "IMPLEMENTING"),
                ("media-playback", "Apply media element loading and playback state", "IMPLEMENTING"),
                ("canvas-rendering", "Preserve canvas bitmap and drawing behavior", "IMPLEMENTING"),
                ("script-execution", "Execute script-dependent document behavior", "N/A:scripting-stage-12.6"),
            ):
                add(family, profile_id, feature, behavior, publication + "#" + feature, "<div id='target'>Athena</div>", status)

    for entry in inventory.get("rml_module_records", []):
        add("RML", entry[0], "module-behavior", entry[1], entry[3], "<body><div id='target'>Athena</div></body>")
    for feature, behavior, reference, probe in (
        ("template-include", "Include templates and instantiate named bodies", "https://mikke89.github.io/RmlUiDoc/pages/rml/templates.html", "<template name='item'><div>Athena</div></template>"),
        ("event-focus", "Route focus, blur and keyboard events", "https://mikke89.github.io/RmlUiDoc/pages/rml/controls.html", "<input id='target' type='text' />"),
        ("event-pointer", "Route click, mouse, wheel and drag events", "https://mikke89.github.io/RmlUiDoc/pages/rml/controls.html", "<button id='target'>Athena</button>"),
        ("event-form", "Route change and submit events", "https://mikke89.github.io/RmlUiDoc/pages/rml/controls.html", "<form><input type='text' /></form>"),
        ("decorator-image", "Render image and sprite decorators", "https://mikke89.github.io/RmlUiDoc/pages/rcss/decorators.html", "#target { decorator: image('pixel.png'); }"),
        ("decorator-gradient", "Render linear and radial gradient decorators", "https://mikke89.github.io/RmlUiDoc/pages/rcss/decorators.html", "#target { decorator: gradient(red, blue); }"),
        ("decorator-ninepatch", "Render ninepatch decorators with bounded atlases", "https://mikke89.github.io/RmlUiDoc/pages/rcss/decorators.html", "#target { decorator: ninepatch('panel.png', 4, 4, 4, 4); }"),
        ("font-effect-outline", "Render outline font effects", "https://mikke89.github.io/RmlUiDoc/pages/rcss/font_effects.html", "#target { font-effect: outline(1px, black); }"),
        ("font-effect-glow", "Render glow font effects", "https://mikke89.github.io/RmlUiDoc/pages/rcss/font_effects.html", "#target { font-effect: glow(2px, red); }"),
        ("font-effect-shadow", "Render shadow font effects", "https://mikke89.github.io/RmlUiDoc/pages/rcss/font_effects.html", "#target { font-effect: shadow(1px, 1px, black); }"),
        ("font-effect-blur", "Render blur font effects", "https://mikke89.github.io/RmlUiDoc/pages/rcss/font_effects.html", "#target { font-effect: blur(2px); }"),
        ("custom-properties", "Resolve RCSS custom properties and var() references", "https://mikke89.github.io/RmlUiDoc/pages/rcss/custom_properties.html", "#target { --accent: red; color: var(--accent); }"),
        ("media-queries", "Evaluate RCSS media queries against the context", "https://mikke89.github.io/RmlUiDoc/pages/rcss/media_queries.html", "@media (width: 640px) { #target { display: block; } }"),
        ("animation-keyframes", "Evaluate RCSS animation keyframes and timing", "https://mikke89.github.io/RmlUiDoc/pages/rcss/animations.html", "@keyframes move { from { left: 0px; } to { left: 10px; } }"),
        ("transition-tweening", "Interpolate supported RCSS properties", "https://mikke89.github.io/RmlUiDoc/pages/rcss/animations.html", "#target { transition: left 1s; }"),
        ("transform-functions", "Evaluate RCSS transforms and transform origins", "https://mikke89.github.io/RmlUiDoc/pages/rcss/animations.html", "#target { transform: translate(1px, 2px); }"),
        ("data-bindings", "Synchronize data binding expressions and dirty views", "https://mikke89.github.io/RmlUiDoc/pages/data_bindings.html", "<div data-text='player.name'>Athena</div>"),
    ):
        add("RML", "RML_BEHAVIOR", feature, behavior, reference, probe)
    add("RML", "RML_BEHAVIOR", "script-plugin", "Execute script plugin behavior",
        "https://mikke89.github.io/RmlUiDoc/pages/rml/documents.html#script",
        "<script>/* script stage */</script>", "N/A:scripting-stage-12.6")

    identities = set()
    for record in records:
        identity = (record["family"], record["module"], record["feature"])
        if identity in identities:
            raise ValueError("duplicate behavior inventory identity: {}".format(identity))
        identities.add(identity)
        if not record["behavior"] or not record["reference"].startswith("https://"):
            raise ValueError("invalid behavior inventory record: {}".format(identity))
    return records
