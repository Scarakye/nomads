# Waits for lane B's Editor turn (after Codex has saved T26 and T23 art), then creates Lvl_Menu. One-off for MS3.
P=/f/UnrealProjects/Nomads; A=$P/nomads_v1/Content/Nomads/Environment/MS3; L=$P/Notes/producer/locks
until ls $A/Materials/*.uasset >/dev/null 2>&1 && ls $A/Remains/*.uasset >/dev/null 2>&1 && [ ! -f $L/editor.lock ] && [ ! -f $L/build.lock ]; do sleep 20; done
sleep 30   # Codex may take the lock again right away (a second script)
bash $P/Notes/ms3-hud-tests/run.sh make_lvl_menu real "create Lvl_Menu" 420
cat $P/nomads_v1/Saved/QA/ms3-hud/make_lvl_menu.json; ls $P/nomads_v1/Content/Maps
