# Campsite behaviour (MS4: T12 without its panel, T13, T8's packing, T6, T7, T9, T10)

Status: **built and through MS4 QA on build 14.** Targets: `Notes/milestones/M4-campsite.md`.
Evidence and remaining intermittent group-move issue: `Notes/qa.md`, MS4 final regression.

## Where it stands
- `ST_Nomad` uses Building, Searching and AtFire. Their tasks set the state tags in C++ on entry, as Rescuing does. See `Notes/behaviour-tests/st_edit_ms4.py`.
- `BuildAnimation` and `SleepAnimation` are bound. The progress and fuel rules live in `Notes/campsite-search.md`.

## What other lanes can use
- **States (tags `Unit.State.*`):** Building, Searching, AtFire, Sleeping. **Order kind** `Build`, event `Unit.Order.Build`.
- **`ANomadsUnit`:** `GetSite()`, `IsWorkingOnSite()`, `IsSiteJobFromPlayer()`, `GetSearch()`, `JoinSite(Site, bByPlayer)`, `LeaveSite()`, `PickNomadsForSite(Site)`, `ChooseDropOffTarget()` (a site or a stockpile). Animation slots `BuildAnimation` (empty = gather animation) and `SleepAnimation` (empty = sitting).
- **Site and nomad:** the nomad's `GetSite()` is the truth. `ANomadsSite::AddNomad` checks, then calls `JoinSite`. `LeaveSite` calls the site's `RemoveNomad`, which must not call back. The site calls `PickNomadsForSite(this)` about once a second.
- **Right-click on a nomad already at that site:** `AddNomad` calls `JoinSite(this, true)`, so the job becomes the player's.
- **`ST_Nomad` root checks, in order:** Should Rest, Rescue, Leave, Search, Build, Go To Fire, Return To Zone, Go To Light. Each must answer "no" while its own state runs, else that state restarts every tick. Return To Zone and Go To Light both lead to Wandering.

## T12: how it works (`RTS/NomadsUnitSites.cpp`, `AI/NomadsSiteNodes.cpp`)
- **Lasting:** the job is kept on the nomad. `GetActiveOrder` answers `Build` when there is a site job, no other order and nothing queued. So tiredness above 0 % and the night don't interrupt it, with no rule of their own.
- **Kept through:** rest from 0 %, an urgent meal, a rescue. `SuspendOrder` skips it unless it was waiting: the job isn't gone, so there is nothing to resume.
- **Ends with:** any player order, boredom, collapse, death, moving with the tribe, "hold still", site finished or removed.
- An ordered move can retry once if it ends before arrival. An invalid destination can still end the order and leave the nomad free to be picked by a site.
- **Picking:** nearest first; a nomad that carries what is missing counts as 20 m nearer; one that knows no source comes last, unless it is in stock. Never more nomads than things left to get. A finished fire gets one.
- **Next step at the site (`NextBuildStep`):** bring what the bag holds, or work → fetch from a stockpile → gather a known resource → search → wait (added by the player) or leave quietly (picked).
- **Claims:** what counts as on its way is the larger of claimed and carried, over the site's other nomads.
- **Gathering for a site** uses the Gathering state. It stops when the need is covered and doesn't go to the stockpile first.

## T13, T8 and loose resources (`AI/NomadsUnitStateTreeNodes.cpp`)
- **T13:** Drop Off goes to a site that needs something in the bag first, then takes the rest to the stockpile. A fire that lacks tomorrow's wood is a site job for one nomad ("Feeding the fire").
- **Spare load:** a partial site delivery or release while carrying material can leave a delivery due. `ShouldDeliverSiteRemainder` sends the nomad to storage when it has a suitable target. Meals and rest can interrupt the trip. A new player order clears it.
- **T8:** Leave goes from stockpile to stockpile while there is room in the bag and stock left: those with water or plants first, then the nearest. The bag is put down only at the first one.
- **Loose resources** take `PickUpSecondsPerUnit` per unit, are logged as "Picked up" and don't increment the journey's gathered-resource totals.

## T6: living in the zone (`RTS/NomadsUnitSites.cpp`, Wander task)
- **`MustStayInZone`:** a zone exists, and the nomad has no order, no site job and isn't leaving. No zone: this boundary rule is inactive.
- **Own choices** (resource, stockpile, whom to watch, where to rest, where to stroll) ask `MayChooseTarget`. `CanDoGatherJob` does too; a job outside the zone is dropped when the nomad next strolls.
- **Walk back (`ShouldReturnToZone`):** aims 2 m* past the nearest edge, else at any point inside it can reach. After a failed try it waits the usual retry pause. While gathering, delivering or watching only the target decides, so a nomad doesn't swing at the edge.
- **May be outside:** eating or drinking, a rescue, a search, a rest once begun, any order. Tired outside: first back in, then rest.
- **At night** Go To Fire is checked before Return To Zone and Go To Light. While the light rule applies, the return-to-zone check yields to it. Own work and rest targets can still be filtered by both rules. The zone is not a path barrier.

## T7: evenings (`ClaimFirePlace`, `FNomadsSitByFireTask`)
- In the dark, free nomads try a burning campsite fire. Own-choice rest, gathering and watching can give way. Exhaustion rest, consumption, rescue and search block the visit.
- Places: a ring of `PlacesPerFire` (8*) at `PlaceDistance` (250 cm*), nearest fire with a reachable seat in the current ring first. All full: rings further out, 170 cm* apart, up to four rings total. Each successive ring adds another `PlacesPerFire` seats.
- A premature arrival retries the walk and can change seats after repeated misses. It sits, faces the fire and recovers stamina until morning or until the fire is out. No place or no way: it tries again after 30 s*.
- `IsSittingToRest()` is now also true at the fire. Without a zone the stroll in the light stays.

## Rescue search (T16; `PickHelpers`, Rescue task phase `RescueSearching`)
- Nobody has the missing thing or knows a source: the collapsed nomad picks one to search. Nearest first; the caller, or who already gets the other thing, only when there is no one else. Not one on a player's order, or with an urgent need.
- It searches inside the Rescuing state, so the rescue can't get lost. It stops when it finds a source, when someone else can bring it, or when it gives up; then it waits beside the target and nobody sends it searching for `SearchRetrySeconds` (120 s*).

## T9: warming up
- A burning, finished campsite fire prevents cold exposure and accelerates recovery even in a cold area. Nearby fires do not stack. No new Cold effects.
- A free nomad uses T7's existing seats by day until Cold reaches zero. Both the decision to go and the seat search use the same reach limit. Daytime seats must be within warming distance. If no warm seat can be reached, the daytime check leaves the current activity running and waits 30 s before trying again. Night visits keep T7's wider choice. Player orders still win.
- The walking reason "Cold: going to the campfire (12 m)" is replaced by the sitting action in the log.

### Where to tune
| Cold in `DA_NomadsCamp` | Default | Meaning |
|---|---|---|
| `WarmRadius` | 400 cm* | Distance from the fire that gives warmth |
| `WarmFactor` | 3* | Multiplier on normal Cold recovery |
| `WarmUpFrom` | 40%* | Minimum Cold to start a daytime trip |
| `WarmUpReach` | 3000 cm* | Maximum daytime trip to the fire, measured in a straight line on the ground |

## T10: sleep at the fire
- At night a tired nomad falls asleep at its place by the burning campfire. A rested nomad sits awake. Sleep is autonomous survival. It keeps the same place, restores stamina at the usual rate and continues even at full stamina. The existing AtFire task sets `Unit.State.Sleeping` and logs the action.
- Morning wakes sleepers, including a cold nomad that stays for warmth. A fire going out ends the visit. Awake nomads eat at the ordinary threshold. A sleeper waits until its need is urgent, then wakes to eat, drink or search. A rescue also wakes it, even while tired.
- Orders wake sleepers. A rested nomad goes immediately. A tired one can still need rest before carrying out a move. At zero stamina the existing compulsory rest still wins.
- `SleepAnimation` plays once and holds the final pose. `A_Biped_Sleep` is bound (an empty slot would use the sitting animation); QA checked lying, waking and standing up on build 14.
- Sleeping nomads are skipped by automatic site recruitment.

### Where to tune
| Existing setting | Meaning |
|---|---|
| Unit → Stamina → Tired Fraction | At or below this fraction of stamina, a nomad by the fire sleeps at night. |
| Unit → Stamina → Stamina Regen Per Second | Same recovery as ordinary rest. |
| Survival → Urgent Threshold | How thirsty or hungry a sleeper must be to wake up. |
| Unit → Animation → Sleep Animation | Shared biped lie-down and held pose. Empty uses Resting Animation. |

## Behaviour details
- Everyone knows the tribe's sites, stockpiles and fires, also unseen. "Must discover" is about resources.
- A remembered thing that is gone is no goal. The nomad doesn't walk there to find out.
- Builders work and search in the dark, because orders ignore the night. A search for food or water in the dark starts only at 80 %.
- Not picked as a builder: a nomad on a player's order, held still, sleeping, tired (25 % or less) or resting from 0 %, with an urgent need, rescuing, bored (60 s, any site), after a failed walk (30 s) or after a search it gave up (120 s).
- Building tires like gathering. Boredom at the site is rolled each time the work starts; who gets bored leaves the site, and another one is picked.
- A rescue the player orders also ends the site job. A delivery the player orders always goes to the stockpile.
- A full bag goes to a stockpile with room first; without one, just enough is put on the ground (`DropLoose`).
- Fetching from a stockpile comes before gathering.
- A nomad that is alone with a collapsed one and knows no source goes searching instead of calling.
- An awake nomad at the fire gets up to eat or drink at the same need as in its free time by day. A sleeper wakes at the urgent threshold.
- Picked nomads with nothing left to do leave the site quietly and are picked again for the work. One the player added stays and waits beside the site.
- In the evening nomads stop their own gathering and watching, also in the light. Bringing wood to a fire goes on.
- If no usable seat is available, the nomad waits for the retry before trying again.

## Decided by the user (2026-12-27)
Loose resources take 5 s per unit to pick up (a change in the Harvest task; the number is World's `PickUpSecondsPerUnit`) · campfires and stockpiles that stand in the Gym make no zone and need no wood · right-click on a finished stockpile still means deliver.
