# Toy Browser Engine

A small browser engine written in C++ to learn how real ones work. It will read an HTML file with embedded CSS and draw it to an image:

```
toybrowser page.html -o page.png
```

**Status:** design only. Nothing is implemented yet.

**Goal:** render a simple styled article, with headings, paragraphs, links, and bold and italic text that wraps properly.

**Non-goals:** speed, security, full standards support, JavaScript, networking, or a window. Some of these appear under [Later](#later).

## How a browser engine works

An engine is a pipeline. Each stage turns one data structure into the next:

```
HTML text -> tokens -> DOM ----\
                                +-> styled DOM -> box tree -> fragments -> display list -> pixels
CSS text  -> tokens -> rules --/
```

| Structure | Question it answers |
|---|---|
| DOM | What is in the document? |
| Styled DOM | What value does every CSS property have on every element? |
| Box tree | Which boxes does the page need? |
| Fragments | Where is each piece, and how big is it? |
| Display list | What do we draw, in what order? |
| Pixels | What color is each dot? |

### One page, start to finish

Here is a page rendered 300px wide. It uses [Ahem](#deterministic-text), a test font in which every character here is exactly 1em wide, so you can check the numbers by hand.

```html
<!doctype html>
<style>
body  { margin: 0; }
.note { color: navy; background-color: #eeeeee; margin: 0; padding: 10px; width: 200px;
        font-family: Ahem; font-size: 20px; line-height: 20px; }
p     { color: black; }
a     { text-decoration: none; }
</style>
<p class="note">Hello <a href="/w">big world</a></p>
```

**1. Tokens.** The tokenizer turns characters into a flat list. For the last line:

```
StartTag p class="note"
Text     "Hello "
StartTag a href="/w"
Text     "big world"
EndTag   a
EndTag   p
```

**2. DOM.** The tree builder nests the tokens. It also adds `html`, `head` and `body`, which the page never wrote. (Whitespace-only text is omitted here.)

```
#document
  html
    head
      style
    body
      p class="note"
        "Hello "
        a href="/w"
          "big world"
```

**3. Style.** Two rules set the color of the `p`. `.note` has specificity (0,1,0) and beats `p` at (0,0,1), even though `p` comes later. Order only breaks ties.

```
p  color: navy   (from .note)
a  color: blue   (from the built-in stylesheet)
```

The link is not navy. Inheritance only applies when *no* rule sets the property on the element, and the built-in stylesheet sets `a { color: blue }`.

**4. Box tree.** `head` and `style` are `display: none`, so they produce no boxes.

```
block html
  block body
    block p
      text "Hello "
      inline a
        text "big world"
```

**5. Fragments.** The content area is 200px wide and each character is 20px.

- `Hello ` takes 120px and `big` takes 60px, reaching 180px.
- The next space and `world` need another 120px, so the line breaks.
- The space at the break is dropped.

```
p      x=0    y=0   w=220  h=60     (content 200x40 + 10px padding on each side)
  line 1
    "Hello "  x=10   y=10  w=120  h=20
    a "big"   x=130  y=10  w=60   h=20
  line 2
    a "world" x=10   y=30  w=100  h=20
```

One `a` element, and one inline box, became **two fragments**. This is why the box tree and the fragments are separate structures.

**6. Display list.** A flat list of drawing commands, back to front. Ahem's baseline is 0.8em below the top of its square, so the first baseline is 10 + 16 = 26.

```
FillRect x=0 y=0 w=220 h=60 #eeeeee
DrawText "Hello " x=10  baseline=26 navy
DrawText "big"    x=130 baseline=26 blue
DrawText "world"  x=10  baseline=46 blue
```

**7. Pixels.** The rasterizer runs each command against a grid of pixels, which is saved as a PNG.

## The stages

### HTML tokenizer

A state machine that reads one character at a time. The same character means different things in different states: `>` ends a tag, but is ordinary text inside a quoted attribute.

- **We support:** tags, attributes, text, comments, doctype, a few entities (`&amp;`, `&lt;`, `&gt;`, `&quot;`, `&nbsp;`), and raw text inside `<style>` and `<title>`.
- **Real engines add:** the full entity table, scripts, and input that arrives in pieces from the network.

### Tree builder

Turns tokens into a tree using a stack of open elements. HTML has no fatal syntax errors: the standard defines a result for every input, however broken.

- **We support:** implied `html`, `head` and `body`; void elements such as `<br>`; implied `</p>` and `</li>`; ignoring stray end tags.
- **Real engines add:** the "adoption agency" algorithm for misnested tags like `<b><i></b></i>`, and special rules for tables.

### CSS parser

Turns CSS text into rules: selectors plus declarations. When it meets a declaration it doesn't understand, it skips to the next `;` or the end of the block and carries on. That is how old browsers survive new CSS.

- **Selectors:** type, `.class`, `#id`, `*`, descendant (`a b`), child (`a > b`), and lists (`a, b`).
- **Values:** keywords, `px`, `em`, `%`, named colors and hex colors.
- **Properties:** `display`, `width`, `height`, `margin`, `padding`, `border`, `color`, `background-color`, `font-family`, `font-size`, `font-weight`, `font-style`, `line-height`, `text-align`, `text-decoration`.
- **Real engines add:** `@media` and other at-rules, `calc()`, pseudo-classes, and hundreds more properties.

### Style

Works out one value for every property on every element:

1. **Match:** find the rules whose selectors match the element.
2. **Cascade:** choose a winner by origin and `!important`, then inline style, then specificity, then source order.
3. **Default:** if nothing was set, inherit from the parent (`color`, fonts, `text-align`) or use the initial value (`margin`, `width`).
4. **Compute:** turn relative values into absolute ones where possible. `em` becomes `px` here. A `%` width has to wait for layout.

Styles come from a small built-in stylesheet, `<style>` elements and `style=""` attributes. The built-in stylesheet is the only reason `<h1>` looks big.

- **Real engines add:** cascade layers, custom properties, and heavy optimization of matching.

### Box tree

Boxes are related to DOM nodes but are not the same thing. Some nodes make no box (`display: none`), and some boxes have no node. If a block contains both text and another block, the text is wrapped in an **anonymous block**, so that a block's children are either all blocks or all inline.

- **We support:** `block`, `inline` and `none`.
- **Real engines add:** flexbox, grid, tables, floats and positioning.

### Block layout

Places blocks from top to bottom. **Widths flow down:** a child's width depends on its parent's. **Heights flow up:** a parent's height depends on its children's. So layout is one recursive walk that sets widths on the way in and heights on the way out.

- **We support:** the box model, `auto` widths and margins, and margin collapsing between siblings.
- **Left out:** margin collapsing between parent and child, so results will sometimes differ from a real browser.

### Inline layout

The hardest part of this project. It places text and inline boxes into lines:

1. **Flatten** the block's inline content into one sequence, marking where inline boxes open and close.
2. **Collapse whitespace** across the sequence, not per node. In `a <b> b</b>` only one space survives.
3. **Find break opportunities.** Ours are spaces and `<br>`. A break can't happen between `foo` and `bar` in `foo<b>bar</b>`.
4. **Fill lines** greedily: add words until the next one doesn't fit. A word wider than the line overflows.
5. **Split inline boxes** that cross a line break into one fragment per line. Left padding and border go on the first fragment only, right ones on the last.
6. **Align** everything on a line to a shared baseline, work out the line's height, then apply `text-align`.

- **Real engines add:** right-to-left text, hyphenation, and Unicode line-breaking rules for languages without spaces.

### Paint and raster

**Paint** walks the fragments and emits a display list: block backgrounds and borders first, then inline content. **Raster** executes that list. It clips shapes to the canvas and blends each glyph's edge pixels with what is already there:

```
result = text_color * coverage + existing_color * (1 - coverage)
```

- **We support:** solid backgrounds, solid borders, text and underlines.
- **Real engines add:** stacking contexts (`z-index`), transforms, images, and GPU compositing.

## Design decisions

**C++20, built with CMake.** C++ is what most of Blink, WebKit and Gecko is written in, so their source will look familiar later.

**Parents own their children.** A DOM node holds its children as `std::unique_ptr` and has a plain pointer back to its parent. No `shared_ptr`: the tree has one clear owner per node, and parent/child cycles of `shared_ptr` would leak.

**`std::variant` for closed sets.** Tokens, CSS values and display commands each have a fixed list of kinds. `std::visit` makes the compiler complain if one is not handled.

**Separate types for each tree.** Storing style and position directly on DOM nodes is tempting, but it fails as soon as one inline box wraps onto two lines.

**`float` pixels in layout, whole pixels only in paint.** Rounding early makes errors add up. Real engines often use fixed-point numbers (Blink uses 1/64 px) because they give exact, repeatable sums. We accept the simpler option.

**Parsers never fail on page content.** They recover, as the standards require. Only file reading and writing can report errors.

**Simple text.** UTF-8 input and one glyph per code point. Real engines use a shaping library for ligatures and scripts such as Arabic.

### Written by hand or borrowed

By hand: both parsers, selector matching, the cascade, layout, line breaking, the display list, and rasterizing boxes.

Borrowed, as single header files copied into the repo:

| Library | Used for |
|---|---|
| [`stb_truetype`](https://github.com/nothings/stb) | Reading fonts and turning glyphs into bitmaps |
| [`stb_image_write`](https://github.com/nothings/stb) | Writing PNG files |
| [`doctest`](https://github.com/doctest/doctest) | Running tests |

`stb_truetype` is not safe on untrusted font files, so the engine only loads fonts shipped in this repo.

## Testing

The main risk is a page that looks wrong with no clue which stage caused it. So every stage can be tested alone.

### Unit tests

For rules with one exact answer: tokenizer states, specificity, width calculation, line breaking.

### Snapshots

Every stage can print its output as stable text:

```
toybrowser page.html --dump=tokens|dom|style|layout|display-list
```

The test runner compares this with a checked-in `.expected` file. When a page breaks, look first at the *earliest* stage whose snapshot changed.

Running the tests with `--bless` overwrites the expected files. Read the diff before committing it, or the snapshot just records the bug.

### Reftests

Two pages that should look the same but get there differently must produce identical pixels. Browser vendors use the same technique. For example, in an 800px viewport with `body { margin: 0 }`:

```html
<!-- center.html -->      <div style="width: 200px; margin: 0 auto">X</div>
<!-- center-ref.html -->  <div style="width: 200px; margin-left: 300px">X</div>
```

No stored images are needed, and the test survives a font change. A few **mismatch** tests check that two pages *differ*, such as bold and normal text.

Reftests have a blind spot: if both pages are wrong in the same way, they still match. Two blank images are identical. So every layout feature also gets a layout snapshot whose numbers were worked out by hand from the spec.

### Deterministic text

Layout tests use **Ahem**, a font made for browser testing. Most of its glyphs are solid squares exactly 1em wide, so five letters at `20px` are exactly 100px wide. No test uses system fonts, which vary between machines.

### Robustness

- Run all tests with AddressSanitizer and UndefinedBehaviorSanitizer on.
- Feed the parsers every prefix of each sample page: the first character, the first two, and so on. They must never crash or hang.

## Roadmap

Finish each milestone's exit test before moving on. If you can answer its questions without looking them up, you have learned what it was there to teach.

| # | Build | Done when | Questions to answer |
|---|---|---|---|
| 0 | CMake, doctest, snapshot runner | A trivial test passes with sanitizers on | What does each sanitizer catch? |
| 1 | Canvas and PNG output | A hard-coded rectangle appears in a PNG | How is a 2D image stored in memory? What happens to shapes partly off-canvas? |
| 2 | DOM and HTML parser | Messy HTML gives the expected DOM dump | Why can't HTML be parsed with a regex? Why does `<p>a<p>b` give siblings? |
| 3 | CSS parser | Bad declarations are skipped and good ones survive | Where does the parser resume after an error? |
| 4 | Selectors and cascade | The style dump shows the right winner for each property | Why match selectors from right to left? How do inherited and initial values differ? |
| 5 | Box tree and block layout | Hand-computed box positions match | Why do widths flow down and heights flow up? When is an anonymous block needed? |
| 6 | Display list and raster | Nested colored boxes render and the reftest runner works | Why have a display list instead of drawing during layout? |
| 7 | Fonts and one line of text | "Hello" sits correctly on its baseline | What are ascent, descent and advance? How does `line-height` add space? |
| 8 | Inline layout | Mixed `<b>`, `<em>` and `<a>` text wraps correctly | Why can one element have several rectangles? Who owns the space at a line break? |
| 9 | Sample article | The whole page renders to a PNG | Which differences from Chrome can you explain? |

Pixels come first, at milestone 1, so there is always a way to see results. Expect milestone 8 to take the longest.

## Setup and layout

Needed: a C++20 compiler and CMake. On macOS:

```
xcode-select --install
brew install cmake
```

Planned structure, none of which exists yet:

```
src/
  html/  css/  dom/  style/  layout/  paint/  text/
  main.cpp
tests/
  unit/  snapshots/  reftests/
third_party/     stb_truetype, stb_image_write, doctest
fonts/           Ahem, plus one open-licensed family (regular, bold, italic)
```

## Reading list

Start with one of these:

- [Let's build a browser engine!](https://limpet.net/mbrubeck/2014/08/08/toy-layout-engine-1.html) by Matt Brubeck. A short series in Rust, very close to milestones 1 to 6.
- [Web Browser Engineering](https://browser.engineering/) by Pavel Panchekha and Chris Harrelson. A free book in Python that goes much further.

Use the standards as reference while you build:

| Milestone | Read |
|---|---|
| 2 | [HTML: parsing](https://html.spec.whatwg.org/multipage/parsing.html) |
| 3 | [CSS Syntax](https://www.w3.org/TR/css-syntax-3/) |
| 4 | [Selectors](https://www.w3.org/TR/selectors-4/), [CSS Cascade](https://www.w3.org/TR/css-cascade-4/) |
| 5 | [CSS 2.2: box model](https://www.w3.org/TR/CSS22/box.html), [widths and heights](https://www.w3.org/TR/CSS22/visudet.html) |
| 6 | [CSS 2.2: painting order](https://www.w3.org/TR/CSS22/zindex.html) |
| 7, 8 | [CSS 2.2: inline formatting](https://www.w3.org/TR/CSS22/visuren.html#inline-formatting), [CSS Text](https://www.w3.org/TR/css-text-3/) |

For testing, see [web-platform-tests on reftests](https://web-platform-tests.org/writing-tests/reftests.html) and [on Ahem](https://web-platform-tests.org/writing-tests/ahem.html).

## Later

Once the article renders, each of these is a good next project:

- **Window and scrolling:** finding what was clicked, and redrawing only what changed.
- **Networking:** URLs, HTTP, and loading stylesheets while parsing.
- **Images:** decoding, and layout when the size isn't known yet.
- **Flexbox:** a layout mode that measures children before placing them.
- **JavaScript:** embed an existing engine, then connect it to the DOM with events and an event loop.
