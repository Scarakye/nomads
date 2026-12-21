# Nomad outline refinement

Designer reports constant jitter at rest, stark black ink and excessive width at maximum zoom. Preserve the exterior-only silhouette and keep the current material as the comparison.

## Stabilize the edge first

1. Record matched sequences of a stationary nomad at 2500 cm and actual maximum zoom. Lock the camera, pose, exposure and resolution. Compare band off and on across frames. Check native and gameplay screen percentage, and log the active AA method.
2. Isolate temporal sampling by briefly disabling temporal AA in the proof only. Separately compare depth rejection on and off in an empty area, then put it back and test a wall and rock. If the crawling changes with AA, compare a supported earlier post-process location where the temporal resolve can smooth the band. Check stencil, scene depth and scene colour alignment there and let the grade act on the ink. If depth rejection drives the instability, inspect the depth delta and tune the tolerance without admitting ink over occluders.
3. Check the node UV space against the texture actually sampled at each stage. Use the correct viewport-to-buffer mapping and texel size for taps, including screen percentage and PIE viewport resizing. Replace a binary ring hit with an antialiased coverage ramp across adjacent radii if edges still pop as the view moves. Keep point sampling for stencil IDs. Recheck performance and avoid changing global AA as the fix.

## Tune width and colour

- Use actual smoothed camera distance or projected unit scale. Prototype 3 px at 1100 cm, 2 px at 2500 cm, 1 px at 4600 cm and 0.75 px at actual maximum if farther out. Interpolate smoothly and use fractional coverage at the edge. Treat these as trial values at 1080p and normalize across output resolutions. Preserve separate tuning for future resource and environment outlines.
- Start with fixed muted charcoal with a warm tint, and compare a softer cool slate. Try an initial display-space swatch around sRGB #51473F at 75% opacity after tonemapping. Convert to the correct material space and match by eye if the pass moves earlier. Compare in sun, shadow and against varied terrain. Try blending with the underlying scene colour before considering sampled character or terrain colour, which could vary at overlaps.

## Checkpoint

Compare fixed-pose recordings and a slow zoom sweep. Check for crawling, sudden thickness changes, facial ink, occlusion leaks and lost separation in crowds. Include near, normal and maximum gameplay zoom, stand/walk, a wall and a rock, and GPU timing against the current band. Send the designer matched clips and stills before changing the default. Keep rollback to the current outline settings.

These are diagnostic tests and proposed starting values. The jitter source is unconfirmed. No art rebake is indicated by the feedback.
