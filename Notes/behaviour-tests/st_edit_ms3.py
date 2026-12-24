# MS3 ST_Nomad edit (lane A): state "Leaving" (T22). Run AFTER the build that has the Leave task's code.
# Re-runnable: skips what exists. Prints the tree before and after, saves only when it compiles, quits a headless Editor.
# Start: Notes/unreal-mcp-lessons.md, "Headless Editor tests" (-ExecCmds="py <this file>"). Take the editor lock first.
import os
import unreal

# The helpers (dump, states, set_data...) are those of the MS1 edit: run its top part, not its changes.
src = open(os.path.join(os.path.dirname(os.path.abspath(__file__)), 'st_edit_ms1.py')).read()
exec(src.split("dump('before')")[0])

dump('before')
root = ed.sub_trees[0]
states = {}
collect_states(root, states)
assert 'Surviving' in states and 'Idle' in states

if 'Leaving' not in states:
    r = root.add_child_state('Leaving', unreal.StateTreeStateType.STATE)
    set_task = r.add_task(S('NomadsSetUnitStateTask'))
    log.append('set state data: %s' % set_data(set_task, '(StateTag=(TagName="Unit.State.Leaving"))'))
    r.add_task(S('NomadsLeaveTask'))
    # Urgent meal first: the same check the working states use, then back here by the root's "Should Leave".
    eat = r.add_transition(TRIGGER.ON_TICK, GOTO, states['Surviving'], unreal.GameplayTag())
    need = r.add_transition_condition(eat, S('NomadsHasSurvivalNeedCondition'))
    log.append('urgent only: %s' % set_data(need, '(bUrgentOnly=True)'))
    r.add_transition(TRIGGER.ON_STATE_COMPLETED, GOTO, states['Idle'], unreal.GameplayTag())
    states['Leaving'] = r
    log.append('+ Leaving state')

if not any('Unit.Order.Leave' in event_of(t) for t in root.transitions):
    t = root.add_transition(TRIGGER.ON_EVENT, GOTO, states['Leaving'], tag('Unit.Order.Leave'))
    log.append('root: + Leave event')


def on_tick(t):
    return str(t.get_editor_property('trigger')).split('.')[-1].startswith('ON_TICK')


if not any(on_tick(t) and target(t) == 'Leaving' for t in root.transitions):
    g = root.add_transition(TRIGGER.ON_TICK, GOTO, states['Leaving'], unreal.GameplayTag())
    root.add_transition_condition(g, S('NomadsShouldLeaveCondition'))
    log.append('root: + Should Leave')

# Order: order events (High), Should Rest, Should Rescue, Should Leave, Should Go To Light, then anything else.
ORDERS = ['Move', 'Gather', 'Consume', 'Meet', 'Deliver', 'Rescue', 'Leave']


def rank(t):
    ev = event_of(t)
    for i, order in enumerate(ORDERS):
        if 'Unit.Order.%s"' % order in ev:
            return i
    for i, name in enumerate(['Resting', 'Rescuing', 'Leaving', 'Wandering']):
        if on_tick(t) and target(t) == name:
            return len(ORDERS) + i
    return len(ORDERS) + 4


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
if compiled:
    log.append('saved: %s' % unreal.EditorAssetLibrary.save_loaded_asset(st))
else:
    log.append('NOT SAVED: the tree did not compile')
unreal.log('\n'.join(log))
if '-unattended' in unreal.SystemLibrary.get_command_line():
    unreal.SystemLibrary.execute_console_command(None, 'QUIT_EDITOR')
