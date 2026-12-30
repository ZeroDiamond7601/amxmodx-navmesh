# Information boundaries for NPC decisions

[Perception](../npc/phases/04-perception-intelligence-pursuit.md) · [Tactical NAV](../navigation/phases/n10-tactical-queries-shared-routes.md) · [Squads](../npc/phases/08-human-tactics-personalities.md) · [Learning](../learning/evaluation.md)

**Design contract.** The engine adapter samples physical truth. NPC Core maintains each actor's knowledge. Every decision service states which view it consumes. Use the same restrictions for zombies, armed zombies and humans, with profile-specific senses and communication.

## Authority and observations

| Consumer | May use | Must withhold |
| --- | --- | --- |
| Physical simulation | Current bodies, support, hull traces and authoritative impact geometry | Unobserved target location, identity and tactical explanation from decision callers |
| Perception | Eligible candidates, verified sight, audible events and contact evidence | Candidates that fail observation, precise source coordinates beyond the sense's accuracy |
| Route and goal selection | Static map, declared public restrictions, permitted discoveries, capabilities and authorized claims | Unseen enemy occupancy, secret objectives, undiscovered private blockers and privileged rejection counts |
| Squad | Messages actually delivered to current members under the active rules | Future messages, former allies' private beliefs and expired sightings |
| Wave director | Verified spawn safety and mode-approved pacing data | Hidden player positions or spawn-veto reasons passed to pursuing actors |
| Operator diagnostics | Authorized audit evidence with retention limits | Unrestricted privileged overlays or raw evidence exposed through NPC decision APIs |

Classify each dynamic fact as public, observed, communicated or physical-only. A mode must declare which map changes are public. Default private actor motion to physical-only. A live collision veto may stop motion immediately. Reveal only the contact or failed attempt the actor could perceive. Prevent repeated remote clearance queries from becoming an occupancy sensor.

## Perception and memory

1. Bound candidate work using distance, floor and reliable potential sets. Unknown visibility continues to direct verification where affordable. Apply field of view and coarse posture tests before detailed body samples. Verify actual weapon contact separately.
2. Store observation kind, originating simulation time, uncertainty, permitted audience, source generation and expiry. Reuse only compatible samples. A deferred scan cannot refresh the age of old evidence.
3. After loss of sight distribute belief over a bounded set of reachable exits using elapsed time, movement envelope and approved aggregate priors. Retain unknown probability for pruned alternatives. Reduce probability only where a completed observation had adequate detection coverage.
4. Use commitment duration, score hysteresis and switching cost for ordinary goals. Immediate safety, invalid targets and revoked orders may interrupt. Compare sparse beliefs against last-known-position search before enabling the additional cost.
5. Model communication delay, failure and channel membership. Check sender provenance and recipient eligibility at delivery. Preserve original evidence age. Clear incompatible memory, reservations and derived preferences during faction change.

## Shared queries

Partition decision fields by authorized knowledge revision, goal set, profile, costs and restrictions. Share physical geometry independently. Filter inputs before ranking, pruning and caching. Redacting the winning score cannot repair a ranking computed from hidden positions. Keep privileged validation results out of decision-facing cache hit flags, completion ordering, debug reasons and shared congestion estimates.

Use neutral pending outcomes when optional work is late. Schedule comparisons at equivalent decision times. An occupied physical landing may veto a committed action's unsafe continuation. It cannot identify the unseen blocker or justify aiming at it. Record the first permitted reveal separately from the first physical difference.

## Paired acceptance trials

| Change between runs | Invariant until lawful reveal |
| --- | --- |
| Hidden player chooses another exit or stands on a remote candidate | Same ranking, goal, steering intent, aim and communicated orders given identical permitted evidence |
| Hidden occupant changes physical collision | Same pre-contact decisions. After contact compare the evidence emitted, allowing genuine motion differences. |
| Different hidden actors change cache pressure | No target inference from rejection details, queue priority or field contents. Record update timing separately. |
| A message is delayed across faction change | No installation of old knowledge in the new faction. |
| A spawn point fails a privileged visibility test | Reinforcement may defer. Existing NPCs gain no target information. |
| An optional learned prior changes | Only approved historical preferences change. Current hidden choices never become features. |

Freeze random streams, profile and public events. Compare intent, evidence and physical outcomes separately in [replay](../testing/testing-replay.md). Minimize the first divergence to its input source and block the affected decision feature until resolved.
