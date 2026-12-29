# M02 geometry lessons

Readers know a Cartesian mesh and elementary calculus. They may have never
worked with cut cells or EB software. Start from the octant and ask them to
predict whether changing the radius changes the count. A useful answer
distinguishes unique faces from incidences and predicts the first contact
with the opposite faces.

The second task follows the two disconnected B patches through a shared
face. Ask which fragments the openings reach and which point or curve
contacts have no ordinary opening. Only then introduce compact storage and
cross-level queries. For the moving section, predict the sign of the change
in radius and compare the two endpoints. The static cap plot and the radius
formula supply the same information without interaction.

## Reproducing the evidence

- The single-cell snippets come from the C++ example. Run the commands on
  the Getting Started page. Compare exported four-material face endpoints
  and fragment IDs with the labels in `four.svg`. The left panel uses the
  analytical equation at x = 15/32 m. In `levels.svg`, group the exported
  interfaces by height, active levels and role. At 25 mm all 48 pieces
  connect ML0 and ML2. Of these, 32 are EB and 16 are openings.
- The sphere views use the exact ray intervals for the four balls in
  `intersecting_balls()`. Their colours encode the active sphere.
  The benchmark CSV selects the original static EB runs (jobs 5236 and 5237)
  from the single-run matrix and three-trial thread table. Plot single runs
  on the scaling graph and medians on the worker graph. Preserve the
  distinction between construction, traversal and verification times.
- Check links in both languages. Keyboard-test the slice input and reset.
  Check figure labels at normal zoom and compare a narrow view. Keep the
  C++ declarations in the separate generated page.

<!-- 2026-12-21 10:59 +0800 | Kunpeng Zhong -->
