# Environment, materials and morphs batch

## Designer decisions

- Resource size always communicates a gathering amount range. Small 10–20, medium 20–50 and large 50–100 are examples. Small grass yields 3 and large grass yields 6. Keep other amounts as recorded. The designer allows collision footprint widths to suit each asset's size, including grass and trees. Verify clicking, gathering stance and movement around the adjusted footprints.
- Campfires are visual placeholders in three sizes. No campfire gameplay.
- Morph palettes may be cartoonish and fantastical and can include markings. A nomad has one morph palette across its assembled body parts.

## Order of work

1. Record Gym footprints, pivots, resource variants and collision. Author three tree sizes, two grass sizes, a scalable dirt stockpile patch, three campfires, and a water surface approach that accepts arbitrary shoreline geometry. Match the low-poly nomads and rock. Organize editable sources, exports and previews by asset under F:/3D Modelling/Projects/Nomads. Use placement rules suited to future generated maps, with overrides for hand-placed set pieces.
2. Producer imports and places the assets in Lvl_Gym for PIE. Compare resource gathering and visibility against the current assets. Preserve stockpile gameplay. Demonstrate water on differently shaped surfaces. Keep campfires display-only.
3. Test material options on actual assets under matched framing and lighting. Cover rock, grass, tree and water resources, grass, dirt, wetlands, rocky ground, forest ground, grassland and mountains, plus a base nomad look independent of genetics. Produce an HTML comparison with actual captures, settings and trade-offs.
4. Test fantastical palette and marking combinations on assembled nomads, including mixed body parts. Produce a separate HTML comparison and an implementation plan covering consistent palette roles, mark placement across seams, asset metadata, morph selection/inheritance integration and fallback for existing art. Keep genetics implementation out of this batch.

## Integration

Claude owns Editor work and coordinates permissions, shared files and the playtest. Keep visual swaps reversible and report tests and assumptions. No global quantity rebalance is implied by the example ranges.
