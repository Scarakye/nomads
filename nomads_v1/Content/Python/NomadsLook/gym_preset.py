"""Persistent, reversible look preset for Lvl_Gym (CP2). Run in the EDITOR world (PIE stopped).
Importing changes nothing.
  apply(confirm=True)   - terrain material instances, sun + sky values, grade volume. Records originals first.
  revert(confirm=True)  - puts back every recorded original and deletes the grade volume.
Originals are stored in gym_original.json (next to this file). Save the level yourself afterwards.
"""
import json
from pathlib import Path
import unreal as ue
from . import PALETTE

FOLDER = "/Game/Nomads/LookDev/Terrain"
PARENT = "/Engine/BasicShapes/BasicShapeMaterial"
GRADE_LABEL = "LOOK_Grade"
STORE = Path(__file__).with_name("gym_original.json")
SUN = dict(intensity=4.0, angle=3.0, rgb=(1, .86, .68))
SKY = dict(intensity=1.2, rgb=(.72, .85, 1))
GRADE = dict(exposure=0.0, contrast=.96, saturation=1.04, gain=(1.025, 1.0, .98))


def _need_editor_world():
    if ue.get_editor_subsystem(ue.UnrealEditorSubsystem).get_game_world():
        raise RuntimeError("End PIE first")
    w = ue.EditorLevelLibrary.get_editor_world()
    if not w.get_path_name().startswith("/Game/Maps/Lvl_Gym."):
        raise RuntimeError("Open Lvl_Gym first")
    return ue.get_editor_subsystem(ue.EditorActorSubsystem).get_all_level_actors()


def _kind(actor):
    label = actor.get_actor_label()
    if "POI" in label or not isinstance(actor, ue.StaticMeshActor):
        return None
    return next((k for k in PALETTE if label.startswith("GYM_" + k)), None)


def _light(actors, cls, comp):
    found = [a for a in actors if isinstance(a, cls)]
    return found[0].get_component_by_class(comp) if len(found) == 1 else None


def _instance(kind, parent):
    path = "%s/MI_Look_%s" % (FOLDER, kind)
    mi = ue.load_asset(path) if ue.EditorAssetLibrary.does_asset_exist(path) else \
        ue.AssetToolsHelpers.get_asset_tools().create_asset(
            "MI_Look_" + kind, FOLDER, ue.MaterialInstanceConstant, ue.MaterialInstanceConstantFactoryNew())
    mi.set_editor_property("parent", parent)
    ue.MaterialEditingLibrary.set_material_instance_vector_parameter_value(
        mi, "Color", ue.LinearColor(*PALETTE[kind], 1))
    ue.EditorAssetLibrary.save_loaded_asset(mi, only_if_is_dirty=False)
    return mi


def apply(*, confirm=False):
    if not confirm:
        raise ValueError("Explicit confirm=True required")
    actors = _need_editor_world()
    sun = _light(actors, ue.DirectionalLight, ue.DirectionalLightComponent)
    sky = _light(actors, ue.SkyLight, ue.SkyLightComponent)
    if not sun or not sky:
        raise RuntimeError("Expected exactly one DirectionalLight and one SkyLight")
    if not STORE.exists():  # never overwrite the true originals
        col = lambda c: [c.r, c.g, c.b, c.a]
        STORE.write_text(json.dumps(dict(
            sun=dict(intensity=sun.get_editor_property("intensity"), angle=sun.get_editor_property("light_source_angle"),
                     color=col(sun.get_editor_property("light_color"))),
            sky=dict(intensity=sky.get_editor_property("intensity"), color=col(sky.get_editor_property("light_color"))),
            mats={"%s|%d" % (a.get_actor_label(), i): (m.get_path_name() if m else None)
                  for a in actors if _kind(a)
                  for i, m in enumerate(a.get_component_by_class(ue.StaticMeshComponent).get_materials())}), indent=1))
    parent = ue.load_asset(PARENT)
    instances, counts = {}, {}
    for a in actors:
        k = _kind(a)
        if not k:
            continue
        if k not in instances:
            instances[k] = _instance(k, parent)
        mesh = a.get_component_by_class(ue.StaticMeshComponent)
        for slot in range(mesh.get_num_materials()):
            mesh.set_material(slot, instances[k])
        counts[k] = counts.get(k, 0) + 1
    sun.set_editor_property("intensity", SUN["intensity"])
    sun.set_editor_property("light_source_angle", SUN["angle"])
    sun.set_light_color(ue.LinearColor(*SUN["rgb"], 1))
    sky.set_editor_property("intensity", SKY["intensity"])
    sky.set_light_color(ue.LinearColor(*SKY["rgb"], 1))
    sky.recapture_sky()
    vol = next((a for a in actors if a.get_actor_label() == GRADE_LABEL), None) or \
        ue.get_editor_subsystem(ue.EditorActorSubsystem).spawn_actor_from_class(ue.PostProcessVolume, ue.Vector(0, 0, 0))
    vol.set_actor_label(GRADE_LABEL)
    vol.set_editor_property("unbound", True)
    vol.set_editor_property("enabled", True)
    s = vol.get_editor_property("settings")
    for key, value in (("auto_exposure_bias", GRADE["exposure"]),
                       ("color_contrast", ue.Vector4(1, 1, 1, GRADE["contrast"])),
                       ("color_saturation", ue.Vector4(1, 1, 1, GRADE["saturation"])),
                       ("color_gain", ue.Vector4(*GRADE["gain"], 1))):
        s.set_editor_property("override_" + key, True)
        s.set_editor_property(key, value)
    vol.set_editor_property("settings", s)
    return dict(terrain=counts, grade_volume=GRADE_LABEL)


def revert(*, confirm=False):
    if not confirm:
        raise ValueError("Explicit confirm=True required")
    actors = _need_editor_world()
    saved = json.loads(STORE.read_text())
    sun = _light(actors, ue.DirectionalLight, ue.DirectionalLightComponent)
    sky = _light(actors, ue.SkyLight, ue.SkyLightComponent)
    c = lambda v: ue.Color(r=v[0], g=v[1], b=v[2], a=v[3])
    sun.set_editor_property("intensity", saved["sun"]["intensity"])
    sun.set_editor_property("light_source_angle", saved["sun"]["angle"])
    sun.set_editor_property("light_color", c(saved["sun"]["color"]))
    sky.set_editor_property("intensity", saved["sky"]["intensity"])
    sky.set_editor_property("light_color", c(saved["sky"]["color"]))
    sky.recapture_sky()
    n = 0
    for a in actors:
        if _kind(a):
            mesh = a.get_component_by_class(ue.StaticMeshComponent)
            for i in range(mesh.get_num_materials()):
                p = saved["mats"].get("%s|%d" % (a.get_actor_label(), i))
                if p:
                    mesh.set_material(i, ue.load_asset(p))
                    n += 1
        elif a.get_actor_label() == GRADE_LABEL:
            ue.get_editor_subsystem(ue.EditorActorSubsystem).destroy_actor(a)
    return dict(slots_restored=n)
