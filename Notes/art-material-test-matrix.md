# Gym material comparison

Use the imported proof assets and the current Gym look as baseline. Capture each option in actual Unreal PIE at matched 55° / 2500 cm and close framing, with fixed exposure, light, outline, actor pose and resolution. Record render settings and measured GPU cost where effects add passes. Keep the candidates reversible.

| Asset or surface | Compare against its current material |
|---|---|
| Rock | Matte carved planes with vertex colours, then restrained mottling at world scale |
| Grass resource | Matte broad blades, then a soft root-to-tip gradient with restrained backlighting |
| Tree | Matte trunk and canopy blocks, then canopy gradient with subtle backlighting |
| Water | Opaque stylized shoreline and ripples, then translucent shallow/deep treatment. Try both basin and bend |
| Terrain grass and grassland | Soft broad variation on grass, and larger sparse colour patches on grassland |
| Dirt and forest ground | Warm matte dirt with broad variation, and darker forest ground with clustered litter colour |
| Wetlands | Soft dampness transition that remains readable at the shore |
| Rocky ground and mountains | Broad rock bands, then height/slope-driven colour separation. Check walkable ramps against adjacent blockers |
| Nomad base | Existing lit vertex colour, soft wrapped lighting, and a restrained two-tone shading ramp. Hold morph palette and outline fixed |

For each ground type, include a plain colour-only treatment and the proposed treatment. Keep texture scale independent of mesh dimensions or placement, and test repeatability on rotated or scaled copies. For resource and nomad tests, include greyscale or equivalent value checks at gameplay distance. For water also capture a short motion comparison if ripples animate.

Return one manifest row per actual tested option with asset, material, key parameter values, framing, image path and observations. Mark untested ideas separately. The Advisor will assemble the HTML from the real captures. Stop for designer review before installing preferred materials globally.
