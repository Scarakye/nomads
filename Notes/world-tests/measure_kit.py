# Measures the building kit for the generated maps: pivots, sizes, which way the ramp rises, values of the Blueprints.
# Reads only, saves nothing. Run: run.ps1 measure_kit -Level /Game/Maps/Lvl_Gym
import json
import os
import traceback
import unreal as ue

HERE = os.path.dirname(os.path.abspath(__file__))
R = {}


def v(p):
    return [round(p.x, 1), round(p.y, 1), round(p.z, 1)]


def mesh(path):
    m = ue.load_asset(path)
    box = m.get_bounding_box()
    out = {"min": v(box.min), "max": v(box.max), "slots": len(m.static_materials)}
    try:
        verts, tris, normals, uvs, tangents = ue.ProceduralMeshLibrary.get_section_from_static_mesh(m, 0, 0)
        top = [p for p in verts if p.z > box.max.z - 1]
        out["verts"] = len(verts)
        out["top_vertices"] = sorted({(round(p.x), round(p.y)) for p in top})
    except Exception as e:
        out["verts"] = repr(e)[:120]
    return out


try:
    for name in ("SM_Cube", "SM_Ramp"):
        R[name] = mesh("/Game/LevelPrototyping/Meshes/" + name)

    actors = ue.get_editor_subsystem(ue.EditorActorSubsystem).get_all_level_actors()
    for a in actors:
        label = a.get_actor_label()
        if "Ramp_T0-T1_Wide" in label or a.get_class().get_name() in ("BP_Water_C", "BP_ResourcePatch_C", "NavMeshBoundsVolume",
                                                                      "PlayerStart", "BP_Campfire_Medium_C"):
            o, e = a.get_actor_bounds(False)
            R["level " + label] = {"class": a.get_class().get_name(), "loc": v(a.get_actor_location()), "yaw": round(a.get_actor_rotation().yaw),
                                   "scale": v(a.get_actor_scale3d()), "origin": v(o), "extent": v(e)}
        elif a.get_class().get_name() in ("PostProcessVolume", "DirectionalLight", "SkyLight", "ExponentialHeightFog", "SkyAtmosphere"):
            R.setdefault("light rig", []).append(label)

    base = "/Game/Nomads/Blueprints/Resources/"
    for name in ("BP_Wood_Small", "BP_Wood_Medium", "BP_Wood_Big", "BP_Grass", "BP_Grass_Large", "BP_Rock_Small", "BP_Rock_Medium",
                 "BP_Rock_Big", "BP_Water"):
        cdo = ue.get_default_object(ue.EditorAssetLibrary.load_blueprint_class(base + name))
        m = cdo.get_editor_property("mesh")
        R[name] = {"amount": cdo.get_editor_property("amount"), "blocks": cdo.get_editor_property("blocks_movement"),
                   "mesh": m.static_mesh.get_name(), "scale": v(m.get_editor_property("relative_scale3d")),
                   "display_scale": v(cdo.get_editor_property("display_scale"))}

    gm = ue.get_default_object(ue.EditorAssetLibrary.load_blueprint_class("/Game/Nomads/Blueprints/BP_NomadsGameMode"))
    for key in ("test_unit_class", "num_test_units", "default_pawn_class", "player_controller_class", "hud_class", "test_unit_spacing"):
        value = gm.get_editor_property(key)
        R["GM " + key] = value.get_name() if hasattr(value, "get_name") else value
except Exception:
    R["error"] = traceback.format_exc()[-1500:]

with open(os.environ["NOMADS_RESULT"], "w") as f:
    json.dump(R, f, indent=1)
ue.SystemLibrary.execute_console_command(None, "QUIT_EDITOR")
