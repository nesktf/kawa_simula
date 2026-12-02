## Entity system
We have the following entities:
- Player
- Bosses
- Enemies
- Projectiles
- Items
- Lasers

All of them should expose customization points in Lua

### Players
type data:
- id and name
- selection sprite/anim set
- stage sprite/anim set
- properties (vel, focus speed, stat limits, etc.)
- spells
- state callbacks
  - on_stage_update (when the stage changes sections?)
  - on_respawn
  - on_death
  - on_spell
  - on_focus
  - on_pickup (pickup zone)
  - on_graze
  - on_kill (enemy kill)
  - on_item (single item collection)
  - on_stat_change (lifes, power, bombs, etc.)

basic instance data:
- transform and motion
  - pos
  - vel
  - rot
  - scale
- visuals
  - sprite/anim handle
  - anim state (frame pos and other playback things)
- stats and score
  - health
  - points
  - power
  - bombs
  - graze
  - life/bomb fragments
  - lua user data
- timers
  - bomb timer
  - respawn timer
  - invulnerability timer

### Bosses
type data:
- attacks; spell/non spells
- stats (health, player points, etc.)
- state callbacks
  - main behaviour coroutine (required, might make the others redundant?)
  - on_stage_update (when the stage changes sections?)
  - on_spawn
  - on_death
  - on_attack (when the attack starts/stops)

basic instance data:
- position and motion
  - pos
  - vel
  - movement params
- visuals
  - sprite/anim handle
  - anim state (frame pos and other playback things)
- stats
  - health
  - damage multipliers (how much a generic projectile damage applies)
  - bomb multiplier (how much a bomb damage applies)
- timers
  - spawn timestamp
  - failed spells count
  - attack timer probably
