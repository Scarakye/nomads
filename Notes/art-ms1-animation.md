# MS1 nomad animation

T7 adds a 0.8-second reach-and-pull loop during active gathering. T8 adds a held side pose with the left paw raised. Build 1 has both assets assigned on BP_NomadsUnit. Headless PIE sampled the gather loop and direct collapse playback on Cat, Dog and Rabbit. See `nomads_v1/Saved/MS1Anim/receipt.txt`.

T7 QA checks the four resource types and exit transitions. T8 rescue and repeat-collapse wait for T4. At the normal RTS camera, check that the grab and raised paw read clearly.

| Where to tune | Setting |
|---|---|
| BP_NomadsUnit > Unit > Animation | GatherAnimation and CollapsedAnimation |

T7 QA passed 32/32 on the 00:06 UTC build across all three body families and four resource types, including travel, arrival, and six exit cases. Evidence: nomads_v1/Saved/QA/gather-anim/result.json. The remaining designer check is grab readability at the normal RTS camera.
