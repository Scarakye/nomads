# Independent test of lane A (MS3 T2, T3, T4, T14, T15, T22 packing)

Tester: MS3 B, 2026-12-24. Headless, test copy, build 9 (04:22 UTC) and build 11 (04:41). Result: **all six green, OK to commit.** No bug in lane A's work.

| Target | Result | What proves it | Not covered |
|---|---|---|---|
| T2 | green | `qa_lane_a.py` orders: move, gather, delivery, meal, meet, rescue while bored: start within 1.5 s, not dropped, still "bored". Natural boredom breaks an old order; the same order again is kept. Travel: a bored nomad moves with the tribe. Lane A `verify_t2t3.py` 20/20 | Order on a work site; group order by real mouse |
| T3 | green | 6 around one, with and without stockpile (lane A). Mine: the 3 min timer runs while waiting and stands still during the hand-over; thirst and hunger; the one who has it gives it; 1 unit quick grab; one caller; others keep their work; a fetcher that drops out is replaced; helpers 20 m off | Nothing left to fetch on the whole map; night |
| T4 | green | Ordered water, wood, rock: 5 units each at 1200 s (one day), a unit every 261 s (250 s work, 80 s rest; "tired doesn't stop an order", user's ★). Own choice: work 187 to 214 s, rest 58 to 62 s. Lane A soak (build 9): 12 nomads, 2 days, 0 deaths, 0 collapses | Balance |
| T14 | green | A full bush, each choice forced by its weight: waits, watches (both keep the order and go to work when free), does something else. Lane A `verify_t14t15.py` | The "4 tries failed" path; how it looks |
| T15 | green | Sitter 10, 13, 14 m away wins over a nomad standing 2 m from the rester | Beyond sight (15 m by day, 4 m at night) nobody is joined |
| T22 packing | green | Full bag of wood: put down, water and food taken first; collapsed one saved first and comes along; a dead one: the other 5 leave. Lane A `verify_t22_pack.py` 8/8 (fair shares, empty stockpile) | An exhausted or stuck nomad at departure; pack mode "supply only" |

**Noticed, not a bug**
- A bush holds about 3 units. A nomad ordered there stops having an order once it is empty, and at night then works only in light.
- The T4 script has one red line left (`own_choice_work`): one stretch of 372 s includes a night without work.
- `soak_t4.py` does not test "5 units without meals" (nomads eat); the T4 row above does.
- Freezing a nomad's status also freezes stamina and the death timer. Lane A's rescue script freezes the collapsed nomad, so it cannot fail on time.
- `sync_test_copy.py tests` deletes result files in the copy (I lost `soak_t4_result.json` this way; its numbers are in lane A's note). It can also rewrite `run_headless.ps1` while another run starts.

**Run again** (in the test copy, lock held): `QA_PART=orders|work|pace|travel|t15`, script `qa_lane_a.py`, result `qa_lane_a_<part>.json`. Time limits 420 / 420 / 500 / 400 / 300 s.
