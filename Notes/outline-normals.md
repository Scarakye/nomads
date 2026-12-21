# Outline normals

Reserve UV channel index 1 for outline normals on opted-in meshes, with UV0 kept for surface textures. If channel 1 is already occupied, stop and coordinate the channel assignment before editing. Use this contract for skeletal and static meshes. Keep vertex colours and shading normals intact.

Bake one normalized, area-weighted average per coincident vertex within each connected shell, shared across its hard edges. For each face corner, express that direction in the imported UV0 tangent basis (tangent, handed bitangent, shading normal). Encode the signed unit vector in two components using standard octahedral encoding mapped to [0,1]. The values Unreal must see are the encoded pair without a V flip. Check the Blender → FBX → Unreal convention and compensate on export or decode exactly once.

In the material vertex path, sample UV1, remap to [-1,1], oct-decode and normalize, then transform Tangent → World through Unreal’s vertex tangent frame and normalize before multiplying by Width for WPO. Preserve the backface mask. Use a material instance switch defaulting off for the existing VertexNormalWS fallback. Enable it only on assets verified to carry the channel. Keep static-mesh lightmap generation from overwriting UV1, and verify channel retention across LODs.

Check tangent parity and reconstruction on hard edges in Unreal, plus skeletal deformation in stand and walk. The baked FBX alone cannot verify the imported tangent frame. Keep separate tunable widths for nomads and environment assets.
