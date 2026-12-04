"""Guard display equations against HTML tokenization before KaTeX runs."""
import re
import textwrap
import unittest
from html.parser import HTMLParser
from pathlib import Path


MODULE = Path(__file__).resolve().parents[2] / "docs/source/rst_files/L_Physics_Models/L01_EUV_mask_plasma_1Dz"
DISPLAY = re.compile(r"(?m)^([ ]*)\.\. math::[ \t]*\n((?:[ \t]*\n|\1[ ]+[^\n]*\n)+)")


class TextContent(HTMLParser):
    def __init__(self):
        super().__init__()
        self.text = []

    def handle_data(self, data):
        self.text.append(data)


@unittest.skipUnless(MODULE.is_dir(), "The documentation sources are in the full repository.")
class FormulaHtmlTests(unittest.TestCase):
    def test_display_tex_survives_browser_html_parsing(self):
        # sphinxcontrib-katex embeds the client-side display TeX in a div.
        # A literal comparison such as 0<z<S can consume the closing delimiter.
        for source in [MODULE.with_suffix(".rst"), *sorted(MODULE.rglob("*.rst"))]:
            rst = source.read_text(encoding="utf-8")
            for match in DISPLAY.finditer(rst):
                line = rst.count("\n", 0, match.start()) + 1
                with self.subTest(page=source.name, line=line):
                    body = textwrap.dedent(match[2]).strip()
                    expected = r"\[" + body + r"\]"
                    dom = TextContent()
                    dom.feed("<div>" + expected + "</div>")
                    dom.close()
                    self.assertEqual("".join(dom.text), expected)


# Contributor: Yinjian Zhao (Codex-assisted) 2026-12-03 14:42 +0800
# Contributor: Yinjian Zhao (Codex-assisted) 2026-12-03 16:10 +0800
