# MS1 campfire and pond
T14 uses animated material sprites and keeps the original campfire meshes for light measurement. T15 uses an animated pond material on BP_Water. Both persisted after Build 5 reload. Evidence: nomads_v1/Saved/MS1Campfire/T14-Embers/visit.txt.
T14 QA checks flame readability, size-dependent light radius and brightness and unchanged gameplay light registration. T15 still needs the visible ENVDISPLAY_Water_Basin hidden in the Gym, then selection, gathering and motion QA.
| Where to tune | Setting |
|---|---|
| Environment/Campfire | M_FireSprites and M_Hearth |
| Global time/weather | CampfireFlicker and mesh-width light scaling |
| Environment/Resources/Water | M_Water_Pond |

The saved fire effect is a static sprite mesh (SM_FireSprites) animated by M_FireSprites. This is the Build 5 headless proof. The planned Niagara system remains a designer review choice. The specialist chose 25 material-animated sprite cards because Geometry Script and MaterialEditingLibrary could author and verify them within the shared ten-minute headless slot. The readback showed 50 triangles, unchanged bounds after reload, and a clean shader compile. Niagara feasibility and comparative performance were untested.
If approved, author a Niagara system with flame and spark emitters, expose per-size dimensions and glow, and replace the FireSprites component on all three campfire Blueprints in an assigned Editor turn. Keep the original SM_Campfire meshes and the existing gameplay light. Recheck fresh spawns and placed actors after reload, size readability, light radius and brightness, and runtime cost.
