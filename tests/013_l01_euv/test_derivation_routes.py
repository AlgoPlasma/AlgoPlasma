"""Public observable bookmarks must select a published formula and its PIC panel."""
from html.parser import HTMLParser
from pathlib import Path
import re
import unittest
from urllib.parse import parse_qs, urlsplit


MODULE = Path(__file__).resolve().parents[2] / "docs/source/rst_files/L_Physics_Models/L01_EUV_mask_plasma_1Dz"
BOOKMARKS = """
early-electrons transition-electrons inverse-electrons on-field off-field off-ne
on-p-density on-m-density on-i-density off-p-density off-m-density off-i-density
on-e-velocity on-p-velocity on-m-velocity off-e-velocity off-p-velocity off-m-velocity
on-e-temperature on-p-temperature on-m-temperature off-e-temperature off-p-temperature
off-m-temperature triatomic-fraction wall-flux mask-voltage
""".split()


class TopicMarkup(HTMLParser):
    def __init__(self, source):
        super().__init__()
        self.ids = set()
        self.quantities = []
        self.atlas_links = []
        self.destination = None
        self.feed(source)

    def handle_starttag(self, tag, attrs):
        attr = dict(attrs)
        if "id" in attr:
            self.ids.add(attr["id"])
        if tag == "template" and "data-quantity" in attr:
            self.quantities.append(attr["data-quantity"])
        if tag == "a":
            href = urlsplit(attr.get("href", ""))
            if href.path == "../formulas.html" and href.fragment.startswith("l01-eq-"):
                self.atlas_links.append(href.fragment)
        if tag == "a" and "l01-topic-destination" in attr.get("class", "").split():
            self.destination = attr


class DerivationRoutes(unittest.TestCase):
    def test_map_links_match_published_atlas_anchors(self):
        atlas = (MODULE / "formulas.rst").read_text(encoding="utf-8")
        # Sphinx emits lowercase HTML ids for these ASCII equation labels.
        labels = {name.lower() for name in re.findall(r"^\.\. _(l01-eq-[\w-]+):$", atlas, re.M)}
        checked = 0
        for page in (MODULE / "maps").glob("*.rst"):
            for fragment in TopicMarkup(page.read_text(encoding="utf-8")).atlas_links:
                with self.subTest(page=page.name, fragment=fragment):
                    self.assertIn(fragment, labels)
                checked += 1
        self.assertGreater(checked, 0)

    def test_published_bookmarks_reach_their_own_result_and_chart(self):
        for slug in BOOKMARKS:
            with self.subTest(slug=slug):
                old = MODULE / "maps" / (slug + ".rst")
                link = TopicMarkup(old.read_text(encoding="utf-8")).destination
                self.assertIsNotNone(link)
                route = urlsplit(link["href"])
                self.assertEqual(parse_qs(route.query).get("quantity"), [slug])
                page = (old.parent / route.path).with_suffix(".rst")
                source = page.read_text(encoding="utf-8")
                target = TopicMarkup(source)
                self.assertEqual(target.quantities.count(slug), 1)
                # Atlas entries use Sphinx labels. Map nodes use HTML ids.
                self.assertTrue(route.fragment in target.ids or
                                f".. _{route.fragment}:" in source)
                for key in ("data-ab", "data-ts"):
                    if key in link:
                        self.assertIn(link[key], target.ids)


# Contributor: Yinjian Zhao (Codex-assisted) 2026-12-03 14:06 +0800
# Contributor: Yinjian Zhao (Codex-assisted) 2026-12-03 15:02 +0800
# Contributor: Yinjian Zhao (Codex-assisted) 2026-12-03 16:10 +0800
