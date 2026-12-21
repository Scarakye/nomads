"""Terrain palette B, permanent in Lvl_Gym (terrain-proof-1, 2026-12-21). Editor world, PIE stopped.
  apply_b(confirm=True)  -> slot 0 of the 3 terrain actors = MI_Proof_* (then save Lvl_Gym)
  revert(confirm=True)   -> puts back the originals in proof_original.json (MI_Look_Tier/Ramp/Ground), then save Lvl_Gym
  readback()             -> current slot-0 material per actor
Run: P=r'F:/UnrealProjects/Nomads/Notes/terrain-proof/terrain_permanent.py'; ns={'__file__':P}; exec(open(P).read(),ns); ns['revert'](confirm=True)
"""
import json
from pathlib import Path
import unreal as ue

FOLDER = "/Game/Nomads/Terrain/Proof/"
STORE = Path(__file__).with_name("proof_original.json")
MAP = {"GYM_Tier1_Plateau": "MI_Proof_Top", "GYM_Ramp_T0-T1_Wide_2cell": "MI_Proof_Ramp", "GYM_Ground_02": "MI_Proof_Ground"}


def _acts():
    if ue.get_editor_subsystem(ue.UnrealEditorSubsystem).get_game_world():
        raise RuntimeError("End PIE first")
    return {a.get_actor_label(): a for a in ue.get_editor_subsystem(ue.EditorActorSubsystem).get_all_level_actors()}


def _set(label_to_path, acts):
    for label, path in label_to_path.items():
        acts[label].get_component_by_class(ue.StaticMeshComponent).set_material(0, ue.load_asset(path))


def readback():
    acts = _acts()
    return {k: acts[k].get_component_by_class(ue.StaticMeshComponent).get_material(0).get_name() for k in MAP}


def apply_b(*, confirm=False):
    if not confirm:
        raise ValueError("confirm=True required")
    _set({k: FOLDER + v for k, v in MAP.items()}, _acts())
    return readback()


def revert(*, confirm=False):
    if not confirm:
        raise ValueError("confirm=True required")
    _set(json.loads(STORE.read_text()), _acts())
    return readback()
