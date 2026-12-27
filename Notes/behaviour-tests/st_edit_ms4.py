# MS4 ST_Nomad edit (Behaviour): states Building (T12, T13), Searching (T14, T16), AtFire (T7, T9, T10), and the walk back
# into the zone (T6). Run once AFTER build 1, in the REAL project (it saves the asset): editor.lock first.
# Re-runnable: skips what exists. Prints the tree before and after, saves only when it compiles, quits a headless Editor.
# Safe before the logic is built: the new checks all answer "no" then.
import os
import unreal

# The helpers (dump, collect_states, set_data...) are those of the MS1 edit: run its top part, not its changes.
src = open(os.path.join(os.path.dirname(os.path.abspath(__file__)), 'st_edit_ms1.py')).read()
exec(src.split("dump('before')")[0])

dump('before')
root = ed.sub_trees[0]
states = {}
collect_states(root, states)
for needed in ('Idle', 'Wandering', 'Gathering', 'Surviving', 'Resting', 'Rescuing', 'Leaving'):
    assert needed in states, needed
for struct in ('NomadsBuildTask', 'NomadsSearchTask', 'NomadsSitByFireTask', 'NomadsShouldBuildCondition',
               'NomadsShouldSearchCondition', 'NomadsShouldGoToFireCondition', 'NomadsShouldReturnToZoneCondition'):
    assert S(struct), 'not in this build: ' + struct


def add_state(name, state_tag, task, urgent_only, then_gather):
    if name in states:
        return
    s = root.add_child_state(name, unreal.StateTreeStateType.STATE)
    set_task = s.add_task(S('NomadsSetUnitStateTask'))
    log.append('%s tag: %s' % (name, set_data(set_task, '(StateTag=(TagName="%s"))' % state_tag)))
    s.add_task(S(task))
    # A meal comes first; the root's checks bring the nomad back here afterwards.
    eat = s.add_transition(TRIGGER.ON_TICK, GOTO, states['Surviving'], unreal.GameplayTag())
    need = s.add_transition_condition(eat, S('NomadsHasSurvivalNeedCondition'))
    if urgent_only:
        log.append('%s urgent only: %s' % (name, set_data(need, '(bUrgentOnly=True)')))
    if then_gather:
        go = s.add_transition(TRIGGER.ON_STATE_COMPLETED, GOTO, states['Gathering'], unreal.GameplayTag())
        s.add_transition_condition(go, S('NomadsHasGatherJobCondition'))
    s.add_transition(TRIGGER.ON_STATE_COMPLETED, GOTO, states['Idle'], unreal.GameplayTag())
    states[name] = s
    log.append('+ state ' + name)


add_state('Building', 'Unit.State.Building', 'NomadsBuildTask', True, True)
add_state('Searching', 'Unit.State.Searching', 'NomadsSearchTask', False, True)
add_state('AtFire', 'Unit.State.AtFire', 'NomadsSitByFireTask', False, False)

if not any('Unit.Order.Build"' in event_of(t) for t in root.transitions):
    root.add_transition(TRIGGER.ON_EVENT, GOTO, states['Building'], tag('Unit.Order.Build'))
    log.append('root: + Build event')

for condition, goal in (('NomadsShouldSearchCondition', 'Searching'), ('NomadsShouldBuildCondition', 'Building'),
                        ('NomadsShouldGoToFireCondition', 'AtFire'), ('NomadsShouldReturnToZoneCondition', 'Wandering')):
    if not any(condition in conds(t) for t in root.transitions):
        g = root.add_transition(TRIGGER.ON_TICK, GOTO, states[goal], unreal.GameplayTag())
        root.add_transition_condition(g, S(condition))
        log.append('root: + ' + condition)

# Order at the root: order events (High), then these checks, then anything else. By condition, not by target: two go to Wandering.
ORDERS = ['Move', 'Gather', 'Consume', 'Meet', 'Deliver', 'Rescue', 'Leave', 'Build']
CHECKS = ['NomadsShouldRestCondition', 'NomadsShouldRescueCondition', 'NomadsShouldLeaveCondition', 'NomadsShouldSearchCondition',
          'NomadsShouldBuildCondition', 'NomadsShouldGoToFireCondition', 'NomadsShouldReturnToZoneCondition',
          'NomadsShouldGoToLightCondition']


def rank(t):
    ev = event_of(t)
    for i, order in enumerate(ORDERS):
        if 'Unit.Order.%s"' % order in ev:
            return i
    for i, name in enumerate(CHECKS):
        if name in conds(t):
            return len(ORDERS) + i
    return len(ORDERS) + len(CHECKS)


wanted = [t.get_editor_property('id') for t in sorted(root.transitions, key=rank)]
for index, guid in enumerate(wanted):
    root.move_transition(guid, index)
for t in root.transitions:
    if event_of(t):
        root.set_transition_priority(t.get_editor_property('id'), HIGH)

SUB.mark_as_modified(st)
result = SUB.compile_with_result(st)
compiled = not SUB.needs_recompile(st)
dump('after')
log.append('compile result: ' + str(result)[:600])
missing_checks = [c for c in CHECKS if not any(c in conds(t) for t in root.transitions)]
log.append('root checks missing: %s' % (missing_checks or 'none'))
if compiled and not missing_checks:
    log.append('saved: %s' % unreal.EditorAssetLibrary.save_loaded_asset(st))
else:
    log.append('NOT SAVED: the tree did not compile, or a root check is missing')
unreal.log('\n'.join(log))
if '-unattended' in unreal.SystemLibrary.get_command_line():
    unreal.SystemLibrary.execute_console_command(None, 'QUIT_EDITOR')
