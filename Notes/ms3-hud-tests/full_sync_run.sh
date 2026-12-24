# One-off: refresh the whole test copy (Lvl_Menu is newer than the last refresh), then run the flow test.
until python F:/UnrealProjects/Nomads/Notes/qa-harness/sync_test_copy.py; do sleep 20; done
bash /f/UnrealProjects/Nomads/Notes/ms3-hud-tests/run.sh verify_ms3_flow copy "lane B flow" 900
cat /f/UnrealProjects/Nomads-test/nomads_v1/Saved/QA/ms3-hud/verify_ms3_flow.json
