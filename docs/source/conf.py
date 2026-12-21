# Configuration file for the Sphinx documentation builder.
#
# For the full list of built-in configuration values, see the documentation:
# https://www.sphinx-doc.org/en/master/usage/configuration.html

# -- Project information -----------------------------------------------------
# https://www.sphinx-doc.org/en/master/usage/configuration.html#project-information

import hashlib
import os
import re
import subprocess
import sys
from pathlib import Path
from docutils import nodes

project = 'AlgoPlasma'
copyright = '2026, Harbin Institute of Technology and AlgoPlasma contributors'
author = 'AlgoPlasma'

# -- General configuration ---------------------------------------------------
# https://www.sphinx-doc.org/en/master/usage/configuration.html#general-configuration

HERE = os.path.dirname(__file__)
sys.path.insert(0, os.path.join(HERE, "_ext"))


DOXYGEN_FILE_REF_RE = re.compile(
    r'<ref\b(?=[^>]*\brefid="[^"]*(?:_8f90|_8F90|_8c)(?:_[^"]*)?")[^>]*>'
    r"(.*?)</ref>",
    re.DOTALL,
)
DOXYGEN_FORTRAN_SIGNATURE_FIXES = (
    ("<type>recursive real function</type>", "<type>real</type>"),
    ("<definition>recursive real function ", "<definition>real "),
    ("<type>subroutine, public</type>", "<type>subroutine</type>"),
    ("<definition>subroutine, public ", "<definition>subroutine "),
    ("<type>real function</type>", "<type>real</type>"),
    ("<definition>real function ", "<definition>real "),
    # Breathe's C++ renderer needs a type without Fortran declaration attributes.
    # Values and Doxygen descriptions of the public constants are retained.
    ("<type>integer, parameter, public</type>", "<type>integer</type>"),
    ("<definition>integer, parameter, public ", "<definition>integer "),
)


def _clean_doxygen_xml_for_sphinx(xml_dir):
    """Make Doxygen's Fortran XML friendlier to Breathe/Sphinx nitpicky builds."""
    xml_dir = Path(xml_dir)
    if not xml_dir.is_dir():
        return

    for xml_file in xml_dir.glob("*.xml"):
        text = xml_file.read_text(encoding="utf-8", errors="ignore")
        updated = DOXYGEN_FILE_REF_RE.sub(lambda match: match.group(1), text)
        for old, new in DOXYGEN_FORTRAN_SIGNATURE_FIXES:
            updated = updated.replace(old, new)
        if updated != text:
            xml_file.write_text(updated, encoding="utf-8")


def _build_doxygen_xml(config, xml_dir, normalize=None):
    """Regenerate API data while keeping unchanged XML stable for Breathe."""
    xml_dir = Path(HERE) / xml_dir
    previous = {
        path: (path.stat().st_mtime_ns, hashlib.sha256(path.read_bytes()).digest())
        for path in xml_dir.glob("*.xml")
    }
    subprocess.run(["doxygen", config], cwd=HERE, check=True)
    if normalize is not None:
        normalize(xml_dir)

    # Breathe marks every page using an XML file as stale when its mtime advances.
    for path, (mtime, digest) in previous.items():
        if path.is_file():
            stat = path.stat()
            if stat.st_mtime_ns != mtime and hashlib.sha256(path.read_bytes()).digest() == digest:
                os.utime(path, ns=(stat.st_atime_ns, mtime))


_build_doxygen_xml("Doxyfile", "_doxygen/xml", _clean_doxygen_xml_for_sphinx)
_build_doxygen_xml("Doxyfile.m02", "_doxygen/m02/xml")

breathe_projects = {
    "AlgoPlasma": os.path.join("_doxygen", "xml"),
    "AlgoPlasmaM02": os.path.join("_doxygen", "m02", "xml"),
}
breathe_default_project = "AlgoPlasma"
nitpick_ignore_regex = [
    ("cpp:identifier", r".*"),
]

extensions = [
    "k05_equations",
    "l01_download",
    "hempt_download",
    "sphinx_rtd_theme",
    "breathe",
    "myst_parser",
    "sphinxcontrib.katex",
    "matplotlib.sphinxext.plot_directive",
    "sphinx.ext.graphviz",
    "myst_parser",
    "sphinx_copybutton",
]

templates_path = ['_templates']
exclude_patterns = [
    "sphinx_rtd_theme",
    # Authoring guidance lives beside the lessons but is not a student page.
    "learning/plasma_waves/AUTHORING_RULES.md",
]

# -- Options for HTML output -------------------------------------------------
# https://www.sphinx-doc.org/en/master/usage/configuration.html#options-for-html-output

html_theme = 'sphinx_rtd_theme'
html_static_path = ['_static']
html_js_files = globals().get('html_js_files', []) + ['J_Fluid/sn_walkthrough_embed.js']
html_extra_path = ['../../LICENSE', '../../NOTICE']
html_show_copyright = False

breathe_default_members = ()

toc_object_entries = False

html_theme_options = {
    'collapse_navigation': False,
    # Tests -> numbered group -> module group -> individual test page.
    'navigation_depth': 4,
}

# ===== matplotlib plot directive settings =====
plot_include_source = False
plot_html_show_source_link = False
plot_formats = [("png", 300)]


REFERENCE_LINK_HEADINGS = ("Reference", "References", "\u53c2\u8003\u6587\u732e")
REFERENCE_HEADING_PATTERN = (
    r"(?:\d+\.\s*)?(?:"
    + "|".join(re.escape(heading) for heading in REFERENCE_LINK_HEADINGS)
    + r")"
)
REFERENCE_SECTION_RE = re.compile(
    r'(<p class="rubric">'
    + REFERENCE_HEADING_PATTERN
    + r"</p>)(.*?)(?=<p class=\"rubric\">|</div>|</section>|$)",
    re.DOTALL,
)
EXTERNAL_REFERENCE_LINK_RE = re.compile(
    r'<a\b(?=[^>]*\bclass="[^"]*\breference\b[^"]*\bexternal\b)'
    r'(?=[^>]*\bhref="https?://)[^>]*>',
    re.DOTALL,
)
LITERATURE_LINK_RE = re.compile(
    r'<a\b(?=[^>]*\bhref="https?://(?:doi\.org|dx\.doi\.org|arxiv\.org|books\.google\.com)/)[^>]*>',
    re.DOTALL,
)


def _add_rel_token(tag, token):
    rel_match = re.search(r'\brel="([^"]*)"', tag)
    if not rel_match:
        return tag[:-1] + f' rel="{token}">'

    tokens = rel_match.group(1).split()
    if token in tokens:
        return tag

    tokens.append(token)
    return tag[: rel_match.start(1)] + " ".join(tokens) + tag[rel_match.end(1) :]


def _mark_reference_link(tag):
    if not re.search(r'\btarget=', tag):
        tag = tag[:-1] + ' target="_blank">'
    tag = _add_rel_token(tag, "noopener")
    tag = _add_rel_token(tag, "noreferrer")
    return tag


def _mark_reference_section_links(match):
    heading, body = match.groups()
    body = EXTERNAL_REFERENCE_LINK_RE.sub(
        lambda link_match: _mark_reference_link(link_match.group(0)),
        body,
    )
    return heading + body


def mark_reference_links_in_html(app, exception):
    if exception is not None or app.builder.name != "html":
        return

    for html_file in Path(app.outdir).rglob("*.html"):
        html = html_file.read_text(encoding="utf-8")
        updated = REFERENCE_SECTION_RE.sub(_mark_reference_section_links, html)
        updated = LITERATURE_LINK_RE.sub(
            lambda link_match: _mark_reference_link(link_match.group(0)),
            updated,
        )
        if updated != html:
            html_file.write_text(updated, encoding="utf-8")


def keep_g03_navigation_shallow(app, pagename, templatename, context, doctree):
    """Keep G03 chapters and selected theory sections at their actual depth."""
    from sphinx import addnodes
    from sphinx.environment.adapters.toctree import TocTree

    root = "rst_files/G_Collision/G03_DSMC"
    chapters = (
        (f"{root}/fundamentals", "Theory & Algorithm"),
        (f"{root}/implementation", "Source Guide"),
    )
    theory_sections = (
        ("g03-physical-foundations", "Physical Foundations"),
        ("g03-rate", "Collision Kernels"),
        ("g03-scattering", "Elastic Scattering"),
        ("g03-calibration", "Transport Calibration"),
        ("g03-collision-schedules", "NTC & Continuous Clock"),
        ("g03-cells", "Cylindrical Cells"),
        ("g03-random", "Random Sampling"),
    )

    def add_theory_sections(item, chapter, chapter_uri, depth):
        if chapter != f"{root}/fundamentals":
            return
        sections = nodes.bullet_list()
        for anchor, title in theory_sections:
            paragraph = addnodes.compact_paragraph()
            paragraph += nodes.reference(
                "", title, internal=True, refuri=f"{chapter_uri}#{anchor}"
            )
            sections += nodes.list_item("", paragraph,
                                        classes=[f"toctree-l{depth + 1}"])
        item += sections

    def list_item_for(reference):
        item = reference.parent
        while item is not None and not isinstance(item, nodes.list_item):
            item = item.parent
        return item

    def render_navigation(**kwargs):
        if kwargs.get("maxdepth") == "":
            kwargs.pop("maxdepth")
        kwargs.setdefault("collapse", True)
        kwargs.setdefault("includehidden", False)
        # The adapter supplies builder tags only on Sphinx versions that need them.
        tree = TocTree(app.env).get_toctree_for(pagename, app.builder, **kwargs)
        if tree is None:
            return ""

        root_uri = app.builder.get_relative_uri(pagename, root)
        for reference in list(tree.findall(nodes.reference)):
            # The sidebar uses the English half of bilingual document and section titles.
            english, separator, translation = reference.astext().partition(" · ")
            if separator and re.search(r"[\u3400-\u9fff]", translation) and not re.search(r"[\u3400-\u9fff]", english):
                reference[:] = [nodes.Text(english)]
            if reference.get("refuri") != root_uri or reference.get("anchorname"):
                continue
            root_item = list_item_for(reference)
            if root_item is None:
                continue

            # Sphinx has already marked the active page's ancestors. Keeping
            # those items preserves the hub highlight even on a detail page.
            depth = next((int(value[len("toctree-l"):]) + 1
                          for value in root_item.get("classes", [])
                          if re.fullmatch(r"toctree-l\d+", value)), 3)
            entries = []
            for chapter, title in chapters:
                chapter_uri = app.builder.get_relative_uri(pagename, chapter)
                for child_ref in list(root_item.findall(nodes.reference)):
                    if (child_ref.get("refuri") == chapter_uri
                            and not child_ref.get("anchorname")):
                        item = list_item_for(child_ref)
                        if item is not None:
                            child_ref[:] = [nodes.Text(title)]
                            item[:] = [child_ref.parent]
                            # Flattened entries must carry their displayed depth.
                            # RTD uses these classes for both active and sibling
                            # indentation; retaining the old depth shifts a link
                            # sideways as soon as it becomes the current page.
                            item["classes"] = [
                                value for value in item.get("classes", [])
                                if not re.fullmatch(r"toctree-l\d+", value)
                            ] + [f"toctree-l{depth}"]
                            add_theory_sections(item, chapter, chapter_uri, depth)
                            entries.append(item)
                        break
                else:
                    # Restore a chapter entry omitted by the current toctree
                    # depth while browsing that chapter's G03 section.
                    if not pagename.startswith(root + "/"):
                        continue
                    paragraph = addnodes.compact_paragraph()
                    paragraph += nodes.reference("", title, internal=True, refuri=chapter_uri)
                    item = nodes.list_item("", paragraph,
                                           classes=[f"toctree-l{depth}"])
                    add_theory_sections(item, chapter, chapter_uri, depth)
                    entries.append(item)
            root_item[:] = [reference.parent]
            if entries:
                root_item += nodes.bullet_list("", *entries)

        return app.builder.render_partial(tree)["fragment"]

    # Keep one selected section tier in the global navigation. Each chapter
    # retains its full local contents in the page body.
    context["toctree"] = render_navigation


def add_m01_page_assets(app, pagename, templatename, context, doctree):
    """Keep EB disclosure styling and math support on the M01 chapter pages."""
    if pagename == "rst_files/M_Boundary" or pagename.startswith("rst_files/M_Boundary/M01_embedded_boundary"):
        base = "M_Boundary/M01_embedded_boundary/"
        app.add_css_file(base + "vendor/katex.min.css")
        app.add_css_file(base + "lecture.css")
        app.add_js_file(base + "lecture.js", defer="defer")
        app.add_js_file(base + "titles.js", defer="defer")


def add_m02_page_assets(app, pagename, templatename, context, doctree):
    """Keep M02 formulas legible offline using the bundled EB KaTeX fonts."""
    module = "M02_multimaterial_eb_geometry"
    root = f"rst_files/M_Boundary/{module}"
    group = pagename == "rst_files/M_Boundary"
    if not (group or pagename.startswith(root) or pagename == f"tests/014_boundary/{module}/index"):
        return

    if not group:
        app.add_css_file("M_Boundary/M01_embedded_boundary/vendor/katex.min.css")
        app.add_css_file(f"M_Boundary/{module}/geometry.css")
    if pagename == root + "/analysis":
        app.add_js_file(f"M_Boundary/{module}/section.js", defer="defer")
    # The group page already loads the bundled copy through add_m01_page_assets.
    context["css_files"] = [
        css for css in context["css_files"]
        if not (css.filename.startswith("https://cdn.jsdelivr.net/npm/katex@")
                and css.filename.endswith("/dist/katex.min.css"))
    ]


def apply_api_toc_setting(app, _domain, _objtype, contentnode):
    # Breathe adds signature names to the ToC even when Sphinx disables them.
    if not app.config.toc_object_entries:
        contentnode.parent["no-contents-entry"] = True


def setup(app):
    app.add_css_file("custom.css")  # Sphinx >= 1.8
    app.add_css_file("ap-home-hero.css")
    app.add_css_file("contributors.css")
    app.add_css_file("g02-docs.css")
    app.add_css_file("g03-docs.css")
    app.add_js_file("ap-language-switch.js")
    app.add_js_file("b04-reference-navigation.js")
    app.add_js_file("g02-display-titles.js")
    app.add_js_file("G_Collision/G03_DSMC/collision-embed.js")
    app.connect("object-description-transform", apply_api_toc_setting)
    app.connect("html-page-context", keep_g03_navigation_shallow)
    app.connect("html-page-context", add_m01_page_assets)
    app.connect("html-page-context", add_m02_page_assets)
    app.connect("build-finished", mark_reference_links_in_html)

# Plasma-wave contribution history (Git author dates; edit time includes timezone).
# 2026-11-19 14:21 +08:00 | Yinjian Zhao | git ee4adc3c832f
# 2026-11-19 16:28 +08:00 | Yinjian Zhao | edit (Codex-assisted)

# M01 contribution history (Git author dates; edit times include timezone).
# 2026-11-29 14:20 +08:00 | Zhe Liu | edit (Codex-assisted)

# Contributor: Yinjian Zhao (Codex-assisted) 2026-12-01 08:43 +0800
# Contributor: Yinjian Zhao (Codex-assisted) 2026-12-01 09:24 +0800
# Documentation navigation contribution history.
# 2026-12-01 10:34 +08:00 | Zhongping Zhao | edit (Codex-assisted)
# Contributor: Yinjian Zhao (Codex-assisted) 2026-12-03 16:10 +0800
# Contributor: Codex (HEMPT source download), 2026-12-07 12:22 +0800
# 2026-12-07 12:22 +08:00 | Yinjian Zhao | HEMPT source download (Codex-assisted)
# 2026-12-09 15:09 +08:00 | Yinjian Zhao | contribution record update (Codex-assisted)

# 2026-12-06 23:23 +08:00 | Zhijun Zhou | edit
# 2026-12-13 19:35 +08:00 | Zhijun Zhou | edit
# 2026-12-13 19:40 +08:00 | Zhijun Zhou | merge D08 documentation configuration
# 2026-12-17 02:04 +08:00 | Yingjie Chen | Codex-assisted
# 2026-12-17 10:48 +08:00 | Zhijun Zhou | edit
# 2026-12-18 16:57 +08:00 | Yingjie Chen | Codex-assisted

# 2026-11-29 14:49 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

# 2026-12-01 16:34 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

# 2026-12-20 17:34 +0800 | Kunpeng Zhong | edit (Codex-assisted)
# 2026-12-21 11:03 +0800 | Kunpeng Zhong | edit (Codex-assisted)
