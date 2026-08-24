# Markdown Conversion

This document tests various aspects of Markdown to HTML conversion, and PDF generation.  

* Build date: `{{ BUILD_DATE }}`
* Build version: `ion {{ ION_VERSION }}` 

The build pipeline uses [`markdown-it-py`](https://markdown-it-py.readthedocs.io) with [`mdit-py-plugins`](https://mdit-py-plugins.readthedocs.io), and there are some additional extensions enabled versus [GitHub Flavored Markdown](https://github.github.com/gfm/) (GFM).

## Math Test

> [!NOTE]
> This section testing math rendering with `MathJAX` for web browsers, or `matplotlib` SVG generation for PDFs.

#### Inline Expressions

inline:   $\pi$ abcdef $h$ Lorem ipsum dolor sit amet, consectetur adipiscing elit. Nulla $h$ et euismod nulla. Curabitur feugiat,

This is an $\mathbf{x}\mapsto \mathbf{x}'=\frac{r_0^2}{\|\mathbf{x}\|^2}\mathbf{x}$ equation.

This is an $\Theta = \theta,\quad \Phi = \phi$ equation.

#### Left Display Blocks

$
e^{i\pi} + 1 = 0
$

$
\Theta = \theta,\quad \Phi = \phi
$

#### Center Display Blocks

$$
\Theta = \theta,\quad \Phi = \phi
$$

Centered display block, with brackets:

$$
\left[ \Theta = \theta,\quad \Phi = \phi \right]
$$

# Tables

| Product Name   | Price  | Quantity |
|:---------------|-------:|---------:|
| Widget Pro     | $29.99 |      150 |
| Gadget Elite   | $45.50 |       87 |
| Tool Master    | $12.00 |      200 |

### Resident Cities

| Name          | Age | City        |
|---------------|-----|-------------|
| Alice         |  30 | [New York](https://wikipedia.com/new_york) |
| Bob           |  25 | Los Angeles |
| Charlie       |  35 | Chicago     |

# Figures

Figures with captions are supported from Markdown via the image's alt text, along with specifying [attributes](https://mdit-py-plugins.readthedocs.io/en/latest/#attributes) like width/height dimensions (or other inline element properties)

![Figure 1 – see the [docs](https://example.com) for details.](assets/test.jpg "Mouseover Title Text"){width="100%"}

`![Figure 1 – see the [docs](https://example.com) for details.](assets/test.jpg "Mouseover Title Text"){width="100%"}`

### 75% Width

![](assets/test.jpg){width="75%"}

`![](assets/test.jpg){width="75%"}`

### Fixed Width (400px)

![Figure 2 – Lorem ipsum dolor sit amet, consectetur adipiscing elit. Nulla et euismod
nulla. Curabitur feugiat, tortor non consequat finibus, justo purus auctor
massa, nec semper lorem quam in massa.](assets/test.jpg){width=400px}

`![Figure 2 – Lorem ipsum dolor sit amet...](assets/test.jpg){width=400px}`

### Align Right

![](assets/test.jpg){.float-right width="40%"}

This image is right-aligned to text. Lorem ipsum dolor sit amet, consectetur adipiscing elit. Nulla et euismod nulla. Curabitur feugiat, tortor non consequat finibus, justo purus auctor
massa, nec semper lorem quam in massa.

`![](assets/test.jpg){.float-right width="40%"}`

# Containers

* https://mdit-py-plugins.readthedocs.io/en/latest/#containers
* https://github.com/markdown-it/markdown-it-container

:::: container
::: container
*Lorem ipsum dolor sit amet, consectetur adipiscing elit. Nulla et euismod
nulla. Curabitur feugiat, tortor non consequat finibus, justo purus auctor
massa, nec semper lorem quam in massa.*
:::
::::

## Admonitions

* https://mdit-py-plugins.readthedocs.io/en/latest/#mdit_py_plugins.admon.admon_plugin
* https://python-markdown.github.io/extensions/admonition/
* https://squidfunk.github.io/mkdocs-material/reference/admonitions/#collapsible-blocks
* https://github.com/commenthol/markdown-it-admon

!!! info Informational Message
    Lorem ipsum dolor sit amet, consectetur adipiscing elit. Nulla et euismod
    nulla. Curabitur feugiat, tortor non consequat finibus, justo purus auctor
    massa, nec semper lorem quam in massa.

!!! quote Quote from XYZ
    Lorem ipsum dolor sit amet, consectetur adipiscing elit. Nulla et euismod
    nulla. Curabitur feugiat, tortor non consequat finibus, justo purus auctor
    massa, nec semper lorem quam in massa.

!!! warning
    *Here be dragons* 🦕

!!! caution
    Please mind the particle accelerator while in operation.

### Collapsible

??? note

    Lorem ipsum dolor sit amet, consectetur adipiscing elit. Nulla et euismod
    nulla. Curabitur feugiat, tortor non consequat finibus, justo purus auctor
    massa, nec semper lorem quam in massa.
    
### Collapsible (initially expanded)

???+ note Expanded Collapsible Admonition

    Lorem ipsum dolor sit amet, consectetur adipiscing elit. Nulla et euismod
    nulla. Curabitur feugiat, tortor non consequat finibus, justo purus auctor
    massa, nec semper lorem quam in massa.
    
## Alerts

* https://docs.github.com/en/get-started/writing-on-github/getting-started-with-writing-and-formatting-on-github/basic-writing-and-formatting-syntax#alerts


> [!NOTE]  
> Highlights information that users should take into account, even when skimming.

> [!TIP]
> Optional information to help a user be more successful.

> [!IMPORTANT]  
> Crucial information necessary for users to succeed.

> [!WARNING]  
> Critical content demanding immediate user attention due to potential risks.

> [!CAUTION]
> Negative potential consequences of an action.

# Footnotes

Lorem Ipsum is simply dummy text of the printing and typesetting industry. Contrary to popular belief, Lorem Ipsum is not simply random text. It has roots in a piece of classical Latin literature from 45 BC, making it over 2000 years old[^1]. Lorem Ipsum comes from sections 1.10.32 and 1.10.33 of "de Finibus Bonorum et Malorum" (The Extremes of Good and Evil) by Cicero, written in 45 BC. 

It is a long established fact that a reader will be distracted by the readable content of a page when looking at its layout[^2]. The point of using Lorem Ipsum is that it has a more-or-less normal distribution of letters, as opposed to using 'Content here, content here', making it look like readable English.

[^1]: Richard McClintock, a Latin professor at Hampden-Sydney College in Virginia.

[^2]: Here's a footnote with multiple blocks.

    Subsequent paragraphs are indented to show that they
belong to the previous footnote.


This is the end of the section demonstrating footnotes.  

## Superscripts

Place superscripted text within caret ^ characters. You must escape any spaces in the superscripted text. Note that you cannot use newline or tab characters, and that nested markup is not supported.

Here is the 1^st^ example of using superscripts:  e^x+2^  
`Here is the 1^st^ example of using superscripts:  e^x+2^`

This superscript^text\ has\ spaces^ followed by normal text.  
`This superscript^text\ has\ spaces^ followed by normal text.`

## Subscripts

Subscripts translate `~text~` within tilde characters to `<sub>`

Here is a subscript~inline~ followed by normal text.

# Typographic components

The `smartquotes` and `replacements` components are intended to improve typography:

`smartquotes` will convert basic quote marks to their opening and closing variants:

- 'single quotes' -> ‘single quotes’
- "double quotes" -> “double quotes”

`replacements` will replace particular text constructs:

- (c), (C) → ©
- (tm), (TM) → ™
- (r), (R) → ®
- (p), (P) → §
- +- → ±
- ... → …
- ?.... → ?..
- !.... → !..
- ,,, → ,
- -- → &ndash
- --- → &mdash

The typography extensions are enabled by default when rendering Markdown.

# Code Blocks

```cpp

/**
 * TTF font loader + text rendering with palletized rasterization.
 */
class Font
{
public:
    // constructor/destructor
    Font(); 
    ~Font();

    // reference caching
    inline void Release();
    inline void AddReference();

    // load from TTF (size is height in pixels)
    static Font* Load(string_view name, float size);
    bool load(string_view name, float size);
    inline bool loaded() const;

    // overlay text
    inline int2 text(Image* image, int x, int y, uint8_t color, string_view str) const;
    inline int2 text(Image* image, int x, int y, uint8_t color, uint8_t levels, string_view str) const;
    kwargs int2 text(Image* image, int x, int y, uint8_t color, string_view fmt, Args&&... args) const;
    kwargs int2 text(Image* image, int x, int y, uint8_t color, uint8_t levels, string_view fmt, Args&&... args) const;
    
    // glyph offsets
    inline int glyph(char c) const;
    inline int offset(char c) const;

    // text dimensions
    inline int width(string_view str) const;
    inline int height(string_view str) const;

    inline int2 extents(string_view str) const;
    inline int4 extents(string_view str, int x, int y) const;
};
```

## Inline Code

Lorem ipsum dolor sit amet, `consectetur adipiscing elit`. Nulla et euismod nulla. [`Curabitur feugiat`](https://wikipedia.com), tortor non consequat finibus, `justo purus auctor massa`, nec semper lorem quam in massa.

## Line Wrapping

`Lorem ipsum dolor sit amet, consectetur adipiscing elit. Nulla et euismod nulla. Curabitur feugiat, tortor non consequat finibus, justo purus auctor massa, nec semper lorem quam in massa.`