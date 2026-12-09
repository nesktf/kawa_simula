-- Annotations in LuaLS format
-- The entire engine Lua API is defined based on this

---@class kawa
kawa = {}

---current mod's ID (from modconfig.lua)
---@return string
function kawa.mod_id() end

---optional `...` arguments are applied using string.format
---@param msg string
---@param ... any
function kawa.log_verbose(msg, ...) end

---optional `...` arguments are applied using string.format
---@param msg string
---@param ... any
function kawa.log_info(msg, ...) end

---optional `...` arguments are applied using string.format
---@param msg string
---@param ... any
function kawa.log_debug(msg, ...) end

---optional `...` arguments are applied using string.format
---@param msg string
---@param ... any
function kawa.log_warn(msg, ...) end

---optional `...` arguments are applied using string.format
---@param msg string
---@param ... any
function kawa.log_error(msg, ...) end

---save a serializable value (number, string, boolean, or plain table)
---under `key`, sandboxed to the current mod's save storage
---@param key string
---@param value any
function kawa.save_data(key, value) end

---load a previously saved value, or `default` if not found.
---@generic T
---@param key string
---@param default? T
---@return T
function kawa.load_data(key, default) end

---delete a saved key from the current mod's save storage
---@param key string
function kawa.delete_data(key) end

---look up a translated string from the mod's lang files.
---optional `...` arguments are applied using string.format
---@param key string
---@param ... any
---@return string
function kawa.translate(key, ...) end

---return the active locale code
---@return string
function kawa.get_locale() end

---pack 0..255 RGBA components into a color integer 0xRRGGBBAA
---@param r integer 0..255
---@param g integer 0..255
---@param b integer 0..255
---@param a? integer 0..255 (default 255)
---@return integer
function kawa.color_rgb(r, g, b, a) end

---pack HSV color (`h` in 0..360, `s`/`v` in 0..1, `a` in 0..255)
---@param h number 0..360
---@param s number 0..1
---@param v number 0..1
---@param a? integer 0..255 (default 255)
---@return integer
function kawa.color_hsv(h, s, v, a) end

---simulation tickrate
---@return integer
function kawa.tickrate() end

---@param secs number
---@return integer
function kawa.secs_to_ticks(secs) end

---@param ticks integer
---@return number
function kawa.ticks_to_secs(ticks) end

---@param a number
---@param b number
---@param t number
---@return number
function kawa.lerp(a, b, t) end

---@param v number
---@param min number
---@param max number
---@return number
function kawa.clamp(v, min, max) end

---@alias Easing
---| "linear"
---| "in_quad" | "out_quad" | "in_out_quad"
---| "in_cubic" | "out_cubic" | "in_out_cubic"
---| "in_sine" | "out_sine" | "in_out_sine"
---| "in_back" | "out_back" | "in_out_back"

---@class Vec2
---@field x number
---@field y number
---@field real number alias to x
---@field imag number alias to y
local Vec2 = {}

---@alias Cmplx Vec2

---distance between two points
---@param a Vec2
---@param b Vec2
---@return number
function kawa.dist(a, b) end

---distance between two points, squared
---@param a Vec2
---@param b Vec2
---@return number
function kawa.dist2(a, b) end

---@param x number
---@param y number
---@return Vec2
function kawa.vec2(x, y) end

---@param r number
---@param angle number
---@return Cmplx
function kawa.polar(r, angle) end

---angle in radians from `a` to `b`
---@param a Vec2
---@param b Vec2
---@return number
function kawa.angle_to(a, b) end

---@class Rect
---@field left number
---@field top number
---@field right number
---@field bottom number
local Rect = {}

---return a number according to the current difficulty
---@param easy? number return on easy modo
---@param normal? number return on normal modo
---@param hard? number return on hard modo
---@param lunatic? number return on lunatic modo
---@param extra? number return on extra stage
---@param phantom? number return on phantom stage
---@return number
function kawa.difficulty_value(easy, normal, hard, lunatic, extra, phantom) end

---@class MoveParams
local MoveParams = {}

---@param x number
---@param y number
---@return MoveParams
function MoveParams:set_vel(x, y) end

---@param x number
---@param y number
---@return MoveParams
function MoveParams:set_acc(x, y) end

---@param ret number | Vec2 scalar damping or cmplx multiplier for spiraling
---@return MoveParams
function MoveParams:set_ret(ret) end

---@param target Vec2
---@param attr number | Vec2
---@param exp? number default 1.0
---@return MoveParams
function MoveParams:set_attr(target, attr, exp) end

---@class MoveParamsOpts
---@field vel? Vec2
---@field acc? Vec2
---@field ret? number | Vec2 default 1.0
---@field attr? number | Vec2
---@field attr_point? Vec2
---@field attr_exp? number default 1.0
local MoveParamsOpts = {}

---construct a custom MoveParams
---@param opts MoveParamsOpts
---@return MoveParams
function kawa.ent_move(opts) end

---constant velocity
---@overload fun(vel: Vec2): MoveParams
---@param vx number
---@param vy number
---@return MoveParams
function kawa.ent_move_linear(vx, vy) end

---starting velocity with constant acceleration
---@param vel Vec2
---@param acc Vec2
---@return MoveParams
function kawa.ent_move_accel(vel, acc) end

---decelerate smoothly (apply ret each tick)
---@param vel Vec2
---@param ret number | Cmplx 
---@return MoveParams
function kawa.ent_move_damp(vel, ret) end

---asymptotically approach `vel1` from `vel0` using retention `ret`
---@param vel0 Vec2
---@param vel1 Vec2
---@param ret number | Cmplx
---@return MoveParams
function kawa.ent_move_lerp(vel0, vel1, ret) end

---asymptotically approach `vel1` from `vel0` with halflife `hl` (in ticks)
---@param vel0 Vec2
---@param vel1 Vec2
---@param hl number
---@return MoveParams
function kawa.ent_move_lerp_hl(vel0, vel1, hl) end

---bullet burst, starts at `vel*(1+boost)` and settles to `vel`
---@param vel Vec2
---@param boost number
---@return MoveParams
function kawa.ent_move_lerp_boost(vel, boost) end

---spring attraction toward `target`.
---@param target Vec2
---@param vel Vec2
---@param attr number | Cmplx
---@param ret? number | Cmplx default 0
---@param exp? number default 1.0
---@return MoveParams
function kawa.ent_move_to(target, vel, attr, ret, exp) end

---same as ent_move_to pre-stepped 1 tick from `origin` (starting with vel = 0)
---@param origin Vec2
---@param target Vec2
---@param attr number | Cmplx
---@param ret? number | Cmplx default 0
---@param exp? number default 1.0
---@return MoveParams
function kawa.ent_move_from_to(origin, target, attr, ret, exp) end

---random float in [0, 1)
---@return number
function kawa.rng_float() end

---random signed float in [-1, 1)
---@return number
function kawa.rng_sfloat() end

---random float in [min, max)
---@param min number
---@param max number
---@return number
function kawa.rng_range(min, max) end

---random integer in [min, max]
---@param min integer
---@param max integer
---@return integer
function kawa.rng_int(min, max) end

---random boolean
---@return boolean
function kawa.rng_bool() end

---returns true with probability `p`
---@param p number
---@return boolean
function kawa.rng_chance(p) end

---randomly returns -1 or 1.
---@return integer
function kawa.rng_sign() end

---random angle in radians [0, 2*pi)
---@return number
function kawa.rng_angle() end

---random unit direction Vec2.
---@return Vec2
function kawa.rng_dir() end

---@alias Entity Enemy | Boss | MultiBoss | BossUnit | Projectile | LaserLine | CurvyLaser | ParametricLaser | Item | VisualSprite | VisualText

---@alias TaskStatus "running" | "suspended" | "dead"
---@alias WaitStatus "signaled" | "canceled" | "timeout"

---@class Event
---@field signal_count integer times this event has been signaled
local Event = {}

---wake up tasks waiting on this event (with values)
---@param ... any
function Event:signal(...) end

---signal only if signal_count == 0
---@param ... any
function Event:signal_once(...) end

---cancel the event, wakes up waiters with status "canceled"
function Event:cancel() end

---@return boolean
function Event:is_signaled() end

---create a custom event
---@return Event
function kawa.create_event() end

---@class TaskEvents
---@field finished Event signaled/cancelled when the task exits/is aborted
local TaskEvents = {}

---@class Task
---@field events TaskEvents
---@field name string optional label
local Task = {}

---cancel the task and all of its children
function Task:cancel() end

---@return boolean
function Task:is_alive() end

---@return TaskStatus
function Task:status() end

---bind this task lifetime to an entity
---when the entity dies, the task does too
---@generic T : Entity
---@param entity T
---@return T
function Task:bind(entity) end

---register a function that runs when the task dies or is cancelled
---@param fn fun(canceled: boolean)
function Task:defer(fn) end

---spawn a task on the active stage scheduler. executes immediately
---@param fn fun(...: any)
---@param ... any
---@return Task
function kawa.spawn_task(fn, ...) end

---spawn a child task owned by the currently running task
---@param fn fun(...: any)
---@param ... any
---@return Task
function kawa.spawn_subtask(fn, ...) end

---spawn a task but wait `ticks` before running it.
---`ticks` < 0 does nothing.
---@param ticks integer
---@param fn fun(...: any)
---@param ... any
---@return Task?
function kawa.spawn_delayed_task(ticks, fn, ...) end

---spawn a child task but wait `ticks` before running it.
---`ticks` < 0 does nothing.
---@param ticks integer
---@param fn fun(...: any)
---@param ... any
---@return Task?
function kawa.spawn_delayed_subtask(ticks, fn, ...) end

---spawn a task that executes after `event` is signaled.
---if `event` is cancelled, `fn` is never called.
---@param event Event
---@param fn fun(...: any)
---@param ... any
---@return Task
function kawa.spawn_task_when(event, fn, ...) end

---spawn a child task that executes after `event` is signaled.
---if `event` is cancelled, `fn` is never called.
---@param event Event
---@param fn fun(...: any)
---@param ... any
---@return Task
function kawa.spawn_subtask_when(event, fn, ...) end

---same as spawn_task_when but runs even if the event is canelled.
---@param event Event
---@param fn fun(...: any)
---@param ... any
---@return Task
function kawa.spawn_task_after(event, fn, ...) end

---same as spawn_subtask_when but runs even if the event is canelled.
---@param event Event
---@param fn fun(...: any)
---@param ... any
---@return Task
function kawa.spawn_subtask_after(event, fn, ...) end

---cancel `target` task when `event` is signaled
---@param event Event
---@param target Task
function kawa.cancel_task_when(event, target) end

---cancel `target` task when `event` is signaled/cancelled
---@param event Event
---@param target Task
function kawa.cancel_task_after(event, target) end

---yield the current running task for a single tick. return ticks waited.
function kawa.task_yield() end

---yield for `ticks` frames
---@param ticks integer
---@return integer ticks waited
function kawa.task_wait(ticks) end

---yield for `secs` seconds (converted to ticks). returns ticks waited.
---@param secs number
---@return integer
function kawa.task_wait_secs(secs) end

---wait for `event` to be signaled/cancelled, with optional timeout (in ticks)
---@param event Event
---@param timeout? integer
---@return WaitStatus status, integer ticks_waited, ...
function kawa.task_wait_for(event, timeout) end

---same as task_wait_event but returns immediately with if already signaled
---@param event Event
---@param timeout? integer
---@return WaitStatus status, integer ticks_waited, ...
function kawa.task_wait_once(event, timeout) end

---wait for `event`. cancel the current task if the event is cancelled.
---@param event Event
---@return integer ticks_waited, ...
function kawa.task_wait_or_die(event) end

---wait until `other` finishes. alias for task_wait_once(other.events.finished)
---@param other Task
---@return integer ticks_waited
function kawa.task_wait_other(other) end

---wait until all subtasks have finished
---@return integer ticks_waited
function kawa.task_wait_subtasks() end

---suspend until canceled (subtasks are still alive)
function kawa.task_stall() end

---currently running task handle
---@return Task
function kawa.task_current() end

---alias for task_current():bind(entity)
---@generic T : Entity
---@param entity T
---@return T
function kawa.task_bind(entity) end

---alias for task_current():defer(fn)
---@param fn fun(canceled: boolean)
function kawa.task_defer(fn) end

---@class StageEvents
---@field input_confirm Event
---@field player_death Event
---@field player_bomb Event
---@field pause Event
---@field resume Event
local StageEvents = {}

---@class HazardClearOpts
---@field pos? Vec2 center of clear area, omit for whole screen
---@field radius? number radius around `pos`
---@field bullets? boolean clear enemy projectiles (default true)
---@field lasers? boolean clear enemy lasers (default true)
---@field to_items? boolean convert cleared hazards into items (default true)
---@field auto_collect? boolean collect spawned cancel items (default true)
---@field force? boolean override `flags.no_clear` (default false)
local HazardClearOpts = {}

---@class Stage
---@field width number playfield width
---@field height number playfield height
---@field center Vec2 playfield center
---@field ticks integer elapsed stage ticks
---@field difficulty Difficulty active difficulty
---@field viewport StageViewport playfield screen-space transform
---@field events StageEvents
local Stage = {}

---returns playfield bounds inset by `margin` (default 0)
---@param margin? number
---@return Rect
function Stage:bounds(margin) end

---check if `pos` is inside playfield bounds padded by `margin` (default 0)
---@param pos Vec2
---@param margin? number
---@return boolean
function Stage:in_bounds(pos, margin) end

---trigger screen shake
---@param strength number
function Stage:shake(strength) end

---clear for enemy bullets and/or lasers
---@param opts? HazardClearOpts
function Stage:clear_hazards(opts) end

---register a skip-mode checkpoint in the stage timeline
---@param name string
function Stage:bookmark(name) end

---show the stage intro title card (defaults to registered stage name/desc)
---@param title? string
---@param subtitle? string
function Stage:show_title(title, subtitle) end

---end the stage early 
function Stage:finish() end

---@class ViewportTransformOpts
---@field ticks integer
---@field easing? Easing default "out_cubic"
---@field pos? Vec2 screen-space position of the playfield frame
---@field scale? Vec2 screen-space scale
---@field rot? number screen-space rotation in radians
local ViewportTransformOpts = {}

---@class StageViewport
---@field pos Vec2 current screen-space position
---@field scale Vec2 current screen-space scale
---@field rot number current screen-space rotation (radians)
local StageViewport = {}

---animate the playfield frame on screen. non-blocking, returns a Task.
---@param opts ViewportTransformOpts
---@return Task
function StageViewport:transform(opts) end

---Reset viewport transform back to the default stage layout.
---@param ticks? integer if > 0, transforms back smoothly
---@param easing? Easing
---@return Task?
function StageViewport:reset(ticks, easing) end

---@class StageRegisterArgs
---@field name string lang key
---@field desc? string lang key
---@field bgm? string default stage BGM ID
---@field timeline fun(stage: Stage) main stage task
---@field playfield_size? Vec2 logical playfield dimensions (default engine standard)
---@field viewport_pos? Vec2 initial screen-space frame position
---@field viewport_scale? Vec2 initial screen-space frame scale
---@field practice_setup? fun(stage: Stage, spell_id: string) bg setup for Spell Practice
local StageRegisterArgs = {}

---@class StageHandle
---@field id string namespaced stage ID
local StageHandle = {}

---@param id string
---@param args StageRegisterArgs
---@return StageHandle
function kawa.register_stage(id, args) end

---@class StoryRegisterArgs
---@field name string lang key
---@field desc? string lang key
---@field stages (string | StageHandle)[] ordered list of stages
---@field extra? string | StageHandle Extra stage
---@field phantom? string | StageHandle Phantom stage
local StoryRegisterArgs = {}

---@param id string
---@param args StoryRegisterArgs
function kawa.register_story(id, args) end

---@alias BlendMode "alpha" | "add" | "multiply"

---@class LaserEvents
---@field killed Event signaled when the laser is destroyed
---@field cleared Event signaled when the laser is cleared by some stage event
---@field activated Event signaled when the colision turns active
local LaserEvents = {}

---@class LaserFlags
---@field no_clear? boolean immune to normal clears
---@field no_graze? boolean cannot be grazed
---@field no_collision? boolean disable collision
---@field no_clear_bonus? boolean don't spawn items along the beam on clear
local LaserFlags = {}

---@class LaserClearOpts
---@field pos? Vec2 center of clear area, omit for whole screen
---@field radius? number radius of clear area
---@field to_items? boolean spawn items along cleared segments (default true)
---@field force? boolean clear even if `flags.no_clear` is set (default false)
local LaserClearOpts = {}

---@class LaserLineArgs
---@field pos Vec2 start point A
---@field target Vec2 end point
---@field width number active beam width
---@field charge_ticks integer warning line duration before collision activates
---@field duration_ticks integer total lifetime in ticks (including charge)
---@field color integer RGBA color
---@field width_exponent? number 0 = flat, 1 = tapered ends (default 1.0)
---@field blend? BlendMode default "add"
---@field flags? LaserFlags
---@field task? fun(laser: LaserLine) task bound to this laser
local LaserLineArgs = {}

---@class LaserLine
---@field pos Vec2
---@field width number
---@field color integer
---@field collision_active boolean
---@field age integer
---@field events LaserEvents
local LaserLine = {}

---@param a Vec2
---@param b Vec2
function LaserLine:set_endpoints(a, b) end

---update beam by origin, angle (rads), and optional length
---@param pos Vec2
---@param angle number
---@param length? number
function LaserLine:set_pos_angle(pos, angle, length) end

---@param to_item? boolean default true
function LaserLine:clear(to_item) end

function LaserLine:kill() end

---@return boolean
function LaserLine:is_alive() end

---@class CurvyLaserArgs
---@field pos Vec2 initial head position
---@field movement MoveParams head movement state
---@field length_ticks integer trail length
---@field duration_ticks integer total lifetime in ticks (deathtime)
---@field width number beam width
---@field color integer RGBA color
---@field width_exponent? number default 1.0
---@field blend? BlendMode default "add"
---@field flags? LaserFlags
---@field task? fun(laser: CurvyLaser) task bound to this laser
local CurvyLaserArgs = {}

---@class CurvyLaser
---@field pos Vec2 current head position
---@field width number
---@field color integer
---@field collision_active boolean
---@field age integer
---@field events LaserEvents
local CurvyLaser = {}

---change head movement
---@param move MoveParams
function CurvyLaser:set_movement(move) end

---@param to_item? boolean default true
function CurvyLaser:clear(to_item) end

function CurvyLaser:kill() end

---@return boolean
function CurvyLaser:is_alive() end

---@class LaserRule
local LaserRule = {}

---pos(t) = origin + vel *  t
---@param vel Vec2
---@return LaserRule
function kawa.laser_rule_linear(vel) end

---pos(t) = origin + vel * t + 0.5 * acc * t^2
---@param vel Vec2
---@param acc Vec2
---@return LaserRule
function kawa.laser_rule_accel(vel, acc) end

---sine laser algon `vel` with perpendicular `amplitude`
---@param vel Vec2
---@param amplitude Vec2
---@param freq number
---@param phase? number default 0
---@return LaserRule
function kawa.laser_rule_sine(vel, amplitude, freq, phase) end

---sine laser with aplitude that grows linearly with `t`
---@param vel Vec2
---@param amplitude number
---@param freq number
---@param phase? number default 0
---@return LaserRule
function kawa.laser_rule_sine_expanding(vel, amplitude, freq, phase) end

---spiral around origin
---@param radius Vec2
---@param turn_speed number rad/tick
---@param time_ofs? number default 0
---@return LaserRule
function kawa.laser_rule_arc(radius, turn_speed, time_ofs) end

---custom parametric curve
---@param fn fun(t: number): Vec2
---@return LaserRule
function kawa.laser_rule(fn) end

---@class ParametricLaserArgs
---@field pos Vec2 curve origin
---@field rule LaserRule parametric curve rule
---@field timespan number window length along curve
---@field duration_ticks integer total lifetime in ticks (deathtime)
---@field width number beam width
---@field color integer RGBA color
---@field speed? number window advance rate (default 1.0)
---@field timeshift? number starting time offset (default 0.0)
---@field width_exponent? number default 1.0
---@field blend? BlendMode default "add"
---@field flags? LaserFlags
---@field task? fun(laser: ParametricLaser) task bound to this laser
local ParametricLaserArgs = {}

---@class ParametricLaser
---@field pos Vec2
---@field width number
---@field speed number
---@field timeshift number
---@field color integer
---@field collision_active boolean
---@field age integer
---@field events LaserEvents
local ParametricLaser = {}

---sample world position along the curve at `t`
---@param t number
---@return Vec2
function ParametricLaser:pos_at(t) end

---@param to_item? boolean default true
function ParametricLaser:clear(to_item) end

function ParametricLaser:kill() end

---@return boolean
function ParametricLaser:is_alive() end

---@param args LaserLineArgs
---@return LaserLine
function Stage:spawn_laser_line(args) end

---@param args CurvyLaserArgs
---@return CurvyLaser
function Stage:spawn_laser_curvy(args) end

---@param args ParametricLaserArgs
---@return ParametricLaser
function Stage:spawn_laser_parametric(args) end

---@param opts? LaserClearOpts
function Stage:clear_lasers(opts) end

---@class ProjectileEvents 
---@field killed Event signaled when the projectile is destroyed
---@field cleared Event signaled when the projectile is cleared by some stage event
local ProjectileEvents = {}

---@class ProjFlags
---@field manual_angle? boolean don't auto rotate to velocity direction
---@field no_clear? boolean ignore normal bullet clears
---@field no_graze? boolean cannot be grazed
---@field no_collision? boolean disable collision detection
---@field no_auto_remove? boolean don't despawn when leaving viewport
---@field indestructible? boolean survives hitting its target
---@field no_spawn_effect? boolean skip spawn flare/fade
---@field no_clear_effect? boolean skip clear VFX
---@field no_clear_bonus? boolean don't convert into cancel item on clear
local ProjFlags = {}

---@class ProjArgs
---@field sprite Sprite | Anim
---@field pos Vec2
---@field movement MoveParams
---@field color? integer RGBA tint
---@field scale? number | Vec2 default 1.0
---@field rot? number initial angle in radians
---@field ang_speed? number angular velocity (rad/tick)
---@field hitbox? number | Vec2 collision radius/elliptical Vec2
---@field graze_size? number | Vec2 graze radius override
---@field blend? BlendMode default "alpha"
---@field layer? DrawLayer draw layer override
---@field spawn_delay? integer ticks of spawn fade before hitbox activates
---@field timeout? integer auto-despawn after N ticks
---@field offscreen_margin? number distance outside viewport before auto-remove
---@field flags? ProjFlags
---@field task? fun(proj: Projectile) task bound to this projectile
local ProjArgs = {}

---@class ProjClearOpts
---@field pos? Vec2 center of clear area, omit for whole screen
---@field radius? number radius of clear area
---@field to_items? boolean convert cleared bullets into items (default true)
---@field force? boolean clear even if `flags.no_clear` is set (default false)
local ProjClearOpts = {}

---@class Projectile
---@field pos Vec2
---@field scale Vec2
---@field rot number
---@field ang_speed number
---@field color integer
---@field age integer ticks alive
---@field events ProjectileEvents
local Projectile = {}

---@param move MoveParams
function Projectile:set_movement(move) end

---@param sprite Sprite | Anim
function Projectile:set_sprite(sprite) end

---remove projectile with clear VFX and item
---@param to_item? boolean default true
function Projectile:clear(to_item) end

---remove this projectile without any effects
function Projectile:kill() end

---@return boolean
function Projectile:is_alive() end

---spawn a single projectile
---@param args ProjArgs
---@return Projectile
function Stage:spawn_proj(args) end

---spawn `count` enemy projectiles using callback `spawner(n)` (1..count).
---@param count integer
---@param spawner fun(n: integer): ProjArgs
---@return Projectile[]
function Stage:spawn_proj_n(count, spawner) end

---clear enemy projectiles on the stage.
---@param opts? ProjClearOpts
function Stage:clear_projs(opts) end

---returns the current stage handle
---@return Stage
function kawa.current_stage() end

---@class Enemy
---@field pos Vec2
---@field hp number
---@field max_hp number
---@field events EnemyEvents
local Enemy = {}

---@param sprite Sprite | Anim
function Enemy:set_sprite(sprite) end

---@param move MoveParams
function Enemy:set_movement(move) end

function Enemy:kill() end

---@return boolean
function Enemy:is_alive() end

---spawns an enemy registered by the id `id`.
---if no namespace is provided it defaults to the mod namespace
---@param id string
---@param ... any
---@return Enemy
function Stage:spawn_enemy(id, ...) end

---@class EnemyRegisterArgs
---@field task fun(enemy: Enemy, ...: any) main task bound to the entity at spawn
---@field sprite? Sprite | Anim sprite or animation bound at spawn
local EnemyRegisterArgs = {}

---add a new enemy type
---@param id string enemy id 
---@param args EnemyRegisterArgs
function kawa.register_enemy(id, args) end

---@class Anim
local Anim = {}

---@class Sprite
local Sprite = {}

---@param id string
---@return Sprite
function kawa.find_sprite(id) end

---@param id string
---@return Anim
function kawa.find_anim(id) end

---@param id string
---@return Font
function kawa.find_font(id) end

---@alias DialogSide "left" | "right"

---@alias PortraitTransition "instant" | "crossfade" | "slide"

---@class Font
local Font = {}

---@class DialogEvents
---@field skip_requested Event signaled when the player confirms
---@field fadeout_began Event signaled when dialog:close() starts
---@field fadeout_ended Event signaled when the dialog closes
local DialogEvents = {}

---@class DialogStyle
---@field font? Font dialog font
---@field box_sprite? Sprite speech box background sprite
---@field box_pos? Vec2 speech box position
---@field text_color? integer default text RGBA color
---@field text_outline? integer default text outline size
---@field focus_color? integer RGBA tint for focused actor
---@field unfocus_color? integer RGBA tint for unfocused actor
---@field transition_ticks? integer ticks for focus/show/hide lerp
---@field card_font_title? Font font for presentation card title
---@field card_font_subtitle? Font font for presentation card subtitle
---@field draw_box? fun(dialog: Dialog, text: string, actor: DialogActor?, alpha: number) custom box renderer
---@field draw_card? fun(dialog: Dialog, text: string, subtitle: string, side: DialogSide, alpha: number) custom card renderer
local DialogStyle = {}

---@class DialogActorArgs
---@field side DialogSide
---@field sprite Sprite | Anim initial sprite or anim
---@field visible? boolean default true
---@field pos? Vec2 actor anchor position
---@field offset? Vec2 offset relative to the anchor position
---@field scale? Vec2 actor scale
---@field speech_color? integer RGBA color for this actor text
local DialogActorArgs = {}

---@class ActorLerpOpts
---@field ticks integer duration
---@field easing? Easing lerp easing, linear by default
---@field pos? Vec2 target position
---@field scale? Vec2 target scale
---@field rot? number target rotation (rads)
---@field alpha? number target opacity (0..1)
---@field color? integer target RGBA colo
local ActorLerpOpts = {}

---@class DialogActor
---@field side DialogSide
---@field pos Vec2
---@field scale Vec2
---@field rot number (rads)
---@field alpha number
---@field color integer
---@field focused boolean 
local DialogActor = {}

---swap sprite with an optional transition
---@param sprite Sprite | Anim
---@param transition? PortraitTransition
---@param ticks? integer
function DialogActor:set_sprite(sprite, transition, ticks) end

---show the actor with optional easing
---@param ticks? integer
---@param easing? Easing
function DialogActor:show(ticks, easing) end

---hide the actor with optional easing
---@param ticks? integer
---@param easing? Easing
function DialogActor:hide(ticks, easing) end

---interpolate actor properties. non-blocking, returns a Task.
---@param opts ActorLerpOpts
---@return Task
function DialogActor:transition(opts) end

---alias for DialogActor:transition()
---@param x number
---@param y number
---@param ticks integer 
---@param easing? Easing
---@return Task
function DialogActor:move_to(x, y, ticks, easing) end

---alias for DialogActor:transition()
---@param sx number
---@param sy number
---@param ticks integer 
---@param easing? Easing 
---@return Task
function DialogActor:scale_to(sx, sy, ticks, easing) end

---shake the actor. non-blocking, returns a Task.
---@param intensity number
---@param ticks integer
---@return Task
function DialogActor:shake(intensity, ticks) end

---remove the actor
function DialogActor:remove() end

---@class DialogOpts
---@field timeout? integer max ticks before continuing
---@field skippable? boolean allow player skipping
---@field auto_focus? boolean focus speaking actor
---@field color? integer override text color for this line
---@field write_cps? number chars written per second
local DialogOpts = {}

---@class DialogCardOpts
---@field side? DialogSide
---@field duration? integer
---@field color? integer text color
local DialogCardOpts = {}

---@class Dialog
---@field events DialogEvents
local Dialog = {}

---create and start a dialog
---@param style? DialogStyle
---@return Dialog
function kawa.dialog_begin(style) end

---check if a dialog is active on the stage
---@return boolean
function kawa.dialog_is_active() end

---add an actor
---@param args DialogActorArgs
---@return DialogActor
function Dialog:add_actor(args) end

---display a dialog and yield until confirmed/timed out.
---@param text string text to show
---@param actor? DialogActor
---@param opts? DialogOpts
---@return WaitStatus
function Dialog:say(text, actor, opts) end

---display a character presentation card. non-blocking.
---@param title string
---@param subtitle string
---@param opts? DialogCardOpts
function Dialog:show_card(title, subtitle, opts) end

---clear the speech box and keep the actors on screen
function Dialog:clear_text() end

---hide the dialog UI without closing it
---@param ticks? integer
function Dialog:hide(ticks) end

---reopen dialog UI
---@param ticks? integer
function Dialog:show(ticks) end

---destroy the dialog. yields until fadeout finishes unless `wait == false`
---@param wait? boolean
function Dialog:close(wait) end

---@alias Difficulty "easy" | "normal" | "hard" | "lunatic" | "extra" | "phantom"

---@class BossEvents
---@field defeated Event signaled on boss defeat
---@field attack_started Event signaled when an attack starts
---@field attack_finished Event siganled when an attack ends
local BossEvents = {}

---@class BossUnitEvents
---@field defeated Event signaled when the unit is defeated
---@field damaged Event signaled when the unit takes damage
local BossUnitEvents = {}

---@class BossAttackEvents
---@field initiated Event signaled when an attack starts (before the start delay)
---@field started Event signaled when an attack runs (after the start delay)
---@field finished Event signaled when an attack ends (hp/timer is 0)
---@field completed Event signaled when an attack ends (after the end delay)
local BossAttackEvents = {}

---@class BossNonSpellArgs
---@field hp number | table<string, number> hp for the units, using num sets it for all
---@field timeout number duration in seconds
---@field task fun(boss: Boss | MultiBoss, spell: BossNonSpell) attack coroutine
---@field start_delay? integer ticks before the attack starts (default 60)
---@field end_delay? integer ticks before the attack ends (default 20)
---@field damage_mult? number override damage multiplier
---@field bomb_mult? number override bomb multiplier
---@field clear_bullets? boolean clear bullets at the end (default true) 
---@field drops? table<string, integer> items droped on finish
local BossNonSpellArgs = {}

---@class BossNonSpell
---@field hp number
---@field max_hp number
---@field time_left number remaining secs
---@field events BossAttackEvents
local BossNonSpell = {}

---@class BossSpellBg
---@field sprite Sprite | Anim front sprite
---@field sprite_back? Sprite | Anim back sprite 
---@field dir Vec2 front sprite movement velocity
---@field dir_back? Vec2 back sprite movement velocity
local BossSpellBg = {}

---@alias BossSpellHp number | table<string, number>

---@class BossSpellArgs
---@field boss string boss ID
---@field stage string stage ID
---@field timeout integer duration in seconds
---@field name string | table<Difficulty, string> lang key for spell name
---@field hp BossSpellHp | fun(idx: number): BossSpellHp hp for the units, using num sets it for all
---@field task fun(boss: Boss | MultiBoss, spell: BossSpell) attack coroutine
---@field survival? boolean if this spellcard is a survival mode spell
---@field bgm? string BGM ID to play in spell practice
---@field difficulties? Difficulty[] difficulties to include this spell (default all minus extra and phantom)
---@field practice? boolean show in spell practice (default true)
---@field bonus_base? integer base spellcard capture bonus score
---@field active_units? string[] units active for this spell
---@field unit_pos? table<string, Vec2> initial unit positions
---@field start_delay? integer ticks before the attack starts (default 60)
---@field end_delay? integer ticks before the attack ends (default 60)
---@field damage_mult? number override damage multiplier
---@field bomb_mult? number override bomb multiplier
---@field bg? BossSpellBg | fun(boss: Boss | MultiBoss, attack: BossSpell) spellcard background renderer/sprite
---@field portrait? Sprite | Anim portrait sprite override
---@field drops? table<string, integer> items droped on finish
local BossSpellArgs = {}

---@class BossSpell
---@field hp number
---@field max_hp number
---@field time_left number remaining secs
---@field events BossAttackEvents
---@field failed boolean if the player died during the spell
local BossSpell = {}

---@class BossSpellHandle
---@field id string namespaced spellcard ID
local BossSpellHandle = {}

---@class BossArgs
---@field name string lang key
---@field desc? string lang key
---@field sprite Sprite | Anim 
---@field shot_hitbox number player shot hitbox radius
---@field hurt_hitbox number player collision hitbox radius
---@field portrait Sprite | Anim default spellcard portrait
---@field setup fun(boss: Boss, stage: Stage, ...: any) init hook on spawn
local BossArgs = {}

---@class BossUnitArgs
---@field sprite Sprite | Anim unit sprite or anim
---@field shot_hitbox number player shot hitbox radius
---@field hurt_hitbox number player collision hitbox radius
---@field id string unit name
---@field active? boolean if the unit is active/hittable at spawn
---@field damage_mult? number
---@field bomb_mult? number
local BossUnitArgs = {}

---@class MultiBossArgs
---@field name string lang key
---@field desc? string lang key
---@field units BossUnitArgs[] 1 to 4 units
---@field setup fun(boss: MultiBoss, stage: Stage, ...: any) init hook on spawn
local MultiBossArgs = {}

---@class BossUnit
---@field id string
---@field index integer
---@field pos Vec2
---@field hp number
---@field max_hp number
---@field shot_hitbox number
---@field hurt_hitbox number
---@field damage_mult number
---@field bomb_mult number
---@field invuln_ticks integer
---@field active boolean
---@field events BossUnitEvents
local BossUnit = {}

---@return boolean
function BossUnit:is_alive() end

---@param sprite Sprite | Anim
function BossUnit:set_sprite(sprite) end

---@param move MoveParams
function BossUnit:set_movement(move) end

---@param dist number
---@param bounds? Rect 
---@param attraction? number
function BossUnit:wander(dist, bounds, attraction) end

---@class MultiBoss
---@field units BossUnit[]
---@field current_attack? BossSpell|BossNonSpell|Task
---@field failed_spells integer
---@field events BossEvents
local MultiBoss = {}

---get an unit by index or string id
---@param id_or_idx integer | string
---@return BossUnit
function MultiBoss:unit(id_or_idx) end

---enqueue a nonspell attack
---@param args BossNonSpellArgs
---@return BossNonSpell
function MultiBoss:enqueue_nonspell(args) end

---enqueue a spellcard attack
---@param id BossSpellHandle | string
---@return BossSpell
function MultiBoss:enqueue_spell(id) end

--enqueue a task in the attack queue
---@param task fun(boss: MultiBoss) task function
function MultiBoss:enqueue_task(task) end

---start running queued attacks
function MultiBoss:engage() end

---end the currently active attack
function MultiBoss:finish_attack() end

---clear the attack queue
function MultiBoss:clear_attacks() end

---defeat the boss immediately
function MultiBoss:kill() end

---@return boolean
function MultiBoss:is_alive() end

---@class Boss
---@field pos Vec2
---@field hp number
---@field max_hp number
---@field current_attack? BossSpell|BossNonSpell|Task
---@field failed_spells integer
---@field events BossEvents
local Boss = {}

---enqueue a nonspell attack
---@param args BossNonSpellArgs
---@return BossNonSpell
function Boss:enqueue_nonspell(args) end

---enqueue a spellcard attack
---@param id BossSpellHandle | string
---@return BossSpell
function Boss:enqueue_spell(id) end

--enqueue a task in the attack queue
---@param task fun(boss: Boss) task function
function Boss:enqueue_task(task) end

---start running queued attacks
function Boss:engage() end

---end the currently active attack
function Boss:finish_attack() end

---clear the attack queue
function Boss:clear_attacks() end

---defeat the boss immediately
function Boss:kill() end

---@return boolean
function Boss:is_alive() end

---@param move MoveParams
function Boss:set_movement(move) end

---@param dist number
---@param bounds? Rect 
---@param attraction? number
function Boss:wander(dist, bounds, attraction) end

---register a boss type
---@param id string
---@param args BossArgs
function kawa.register_boss(id, args) end

---register a boss type, multiboss overload
---@param id string
---@param args MultiBossArgs
function kawa.register_multiboss(id, args) end

---register a boss spellcard
---@param id string
---@param args BossSpellArgs
---@return BossSpellHandle
function kawa.register_spellcard(id, args) end

---spawn a registered boss on the stage
---@param id string
---@param ... any forwarded to the setup hook
---@return Boss|MultiBoss
function Stage:spawn_boss(id, ...) end

---@alias TargetEntity Enemy | BossUnit

---find the nearest alive, hittable enemy or active boss unit to `pos`
---@param pos Vec2
---@param max_dist? number optional max search radius
---@return TargetEntity?
function Stage:nearest_enemy(pos, max_dist) end

---return all alive, hittable enemies and active boss units within `radius` of `pos`
---@param pos Vec2
---@param radius number
---@return TargetEntity[]
function Stage:enemies_in_radius(pos, radius) end

---return the currently active boss on the stage, if any
---@return (Boss | MultiBoss)?
function Stage:get_boss() end

---@class EnemyEvents
---@field killed Event
local EnemyEvents = {}

---@class PlayerEvents
---@field shoot Event signaled each tick the player is actively shooting
---@field bomb_used Event signaled when a bomb activates
---@field hit Event signaled on lethal hit (in deathbomb window)
---@field death Event signaled when death is confirmed
---@field respawn Event signaled when player regains control after death
---@field focus_changed Event signaled on focus toggle, passes `is_focused: boolean`
---@field power_changed Event signaled when power changes, passes `new_power, old_power`
---@field graze Event signaled on graze, passes `pos: Vec2`
---@field item_collected Event signaled on pickup, passes `item_type: string, value: number`
local PlayerEvents = {}

---@class PlayerAnims
---@field idle Sprite | Anim
---@field left? Sprite | Anim
---@field right? Sprite | Anim
---@field idle_to_left? Anim
---@field idle_to_right? Anim
local PlayerAnims = {}

---@class PlayerStats
---@field speed number unfocused move speed in units/tick
---@field focus_speed number focused move speed in units/tick
---@field hitbox number lethal collision radius (default 2.5)
---@field graze_radius? number graze detection radius (default 24)
---@field pickup_radius? number item magnet radius (default 32)
---@field poc_line? number Y threshold for point of collection
---@field deathbomb_ticks? integer grace time after hit in frames (default 8)
---@field max_power? number default 4.0
local PlayerStats = {}

---@class ShotTypeArgs
---@field id string unique identifier
---@field name string lang key for shot type name
---@field desc? string lang key for shot type description
---@field spell_name string lang key for bomb/spellcard name
---@field bomb_duration? integer default bomb invuln/lock duration in ticks (default 180)
---@field bomb_portrait? Sprite | Anim bomb cut-in portrait override
---@field stats? PlayerStats per shot stat overrides
---@field shot fun(player: Player, stage: Stage) shooting task, triggered while holding shoot
---@field bomb fun(player: Player, stage: Stage) spellcard task
---@field setup? fun(player: Player, stage: Stage) stage controller task
local ShotTypeArgs = {}

---@class PlayerArgs
---@field name string lang key
---@field desc? string lang key
---@field anims PlayerAnims character movement animations
---@field portrait Sprite | Anim character select / default bomb portrait
---@field stats PlayerStats base character stats
---@field shots ShotTypeArgs[] 1 to 8 shot types
local PlayerArgs = {}

---@class Player
---@field pos Vec2
---@field vel Vec2
---@field focus_delta number smooth 0..1 interpolation (0 = unfocused, 1 = focused)
---@field is_focused boolean
---@field is_shooting boolean
---@field is_bombing boolean
---@field lives integer
---@field bombs integer
---@field power number
---@field score integer
---@field graze integer
---@field invuln_ticks integer
---@field events PlayerEvents
local Player = {}

---@param ticks integer
function Player:set_invuln(ticks) end

---@param amount integer
function Player:add_score(amount) end

---@param amount number
function Player:add_power(amount) end

---@return boolean
function Player:is_alive() end

---register a playable character and shot types
---@param id string
---@param args PlayerArgs
function kawa.register_player(id, args) end

---returns the active player handle on the stage
---@return Player
function kawa.current_player() end

---@class ShotArgs
---@field sprite Sprite | Anim
---@field pos Vec2
---@field movement MoveParams
---@field damage number damage dealt on hit
---@field color? integer RGBA tint
---@field scale? number | Vec2 default 1.0
---@field rot? number
---@field ang_speed? number
---@field hitbox? number | Vec2
---@field blend? BlendMode default "alpha"
---@field timeout? integer
---@field flags? ProjFlags
---@field task? fun(shot: Projectile) shot task
local ShotArgs = {}

---@param args ShotArgs
---@return Projectile
function Stage:spawn_shot(args) end

---@param count integer
---@param spawner fun(n: integer): ShotArgs
---@return Projectile[]
function Stage:spawn_shot_n(count, spawner) end

---@class ItemEvents
---@field collected Event signaled right before removal when picked up (passes `player, value`)
---@field killed Event signaled when the item is removed (collected or fell offscreen)
local ItemEvents = {}

---@class ItemRegisterArgs
---@field sprite Sprite | Anim main item sprite
---@field indicator? Sprite indicator when item is above the playfield
---@field hitbox? number pickup radius override
---@field auto_collect? boolean magnet on PoC line / collect_all_items() (default true)
---@field on_collect? fun(item: Item, player: Player, value: number) runs on pickup (`value` is 0.1..1.0 based on height/PoC)
---@field task? fun(item: Item, ...: any) task bound to the item
local ItemRegisterArgs = {}

---@class Item
---@field pos Vec2
---@field scale Vec2
---@field color integer
---@field auto_collect boolean
---@field events ItemEvents
local Item = {}

---@param move MoveParams
function Item:set_movement(move) end

---@param sprite Sprite | Anim
function Item:set_sprite(sprite) end

---make this item be auto collected like the PoC
---@param speed? number optional magnet speed override
function Item:magnet_to_player(speed) end

function Item:kill() end

---@return boolean
function Item:is_alive() end

---register a new item type
---@param id string
---@param args ItemRegisterArgs
function kawa.register_item(id, args) end

---spawn a registered item at `pos`, defaults to current mod namespace if missing
---@param id string
---@param pos Vec2
---@param ... any forwarded to `task(item, ...)`
---@return Item
function Stage:spawn_item(id, pos, ...) end

---spawn multiple registered items scattered around `pos`
---@param pos Vec2
---@param counts table<string, integer>
---@return Item[]
function Stage:spawn_items(pos, counts) end

---trigger PoC magnet on all active items with `auto_collect == true`
function Stage:collect_all_items() end

---@alias BGMStatus "stopped" | "playing" | "paused"

---@class BGMPlayOpts
---@field loop? boolean loop the track (default true)
---@field fade_in? number fade-in duration in seconds (default 0)
---@field start_pos? number start playback at this position in seconds (default 0)
---@field restart? boolean restart from start_pos even if already playing this track (default false)
---@field show_title? boolean show the BGM corner banner if title is defined (default true)
local BGMPlayOpts = {}

---@class SFXPlayOpts
---@field volume? number volume multiplier 0..1 (default 1.0)
---@field pitch? number pitch/speed multiplier (default 1.0)
---@field pan? number stereo pan -1 (left) .. 1 (right) (default 0)
---@field cooldown? integer override min ticks before this SFX can trigger again
---@field replace? boolean stop any currently playing instance of this SFX first (default false)
local SFXPlayOpts = {}

---@class SFXHandle
local SFXHandle = {}

---stop this playing SFX instance
function SFXHandle:stop() end

---play a registered BGM, uses current mod namespace if absent
---@param id string
---@param opts? BGMPlayOpts
function kawa.bgm_play(id, opts) end

---stop the current BGM with an optional fade-out in seconds
---@param fade_out? number default 0
function kawa.bgm_stop(fade_out) end

function kawa.bgm_pause() end
function kawa.bgm_resume() end

---seek current BGM to `secs` seconds
---@param secs number
function kawa.bgm_seek(secs) end

---current BGM playback position in seconds
---@return number
function kawa.bgm_tell() end

---@return BGMStatus
function kawa.bgm_status() end

---returns the ID of the currently playing BGM, or nil
---@return string?
function kawa.bgm_current() end

---play a registered SFX on the gameplay channel (paused when stage pauses)
---@param id string
---@param opts? SFXPlayOpts
---@return SFXHandle?
function kawa.sfx_play(id, opts) end

---looping SFX, call every tick while active. stops on the first tick it isn't called
---@param id string
function kawa.sfx_play_loop(id) end

---play an SFX on the UI channel (not paused when stage is paused)
---@param id string
---@param opts? SFXPlayOpts
---@return SFXHandle?
function kawa.sfx_play_ui(id, opts) end

---stop all currently playing gameplay SFX
function kawa.sfx_stop_all() end

---@alias DrawLayer
---| "bg"        -- stage background / spellcard bg
---| "enemy"     -- enemies, bosses, magic circles
---| "player"    -- player & player shots
---| "bullet"    -- enemy projectiles
---| "laser"     -- lasers
---| "particle"  -- VFX particles (default for particles)
---| "overlay"   -- above gameplay, below dialog/HUD
---| "ui"        -- HUD / dialog layer

---@alias TextAlign "left" | "center" | "right"

---@class VisualEvents
---@field killed Event signaled when the visual is destroyed or expires
local VisualEvents = {}

---@class VisualTransformOpts
---@field ticks integer
---@field easing? Easing default "linear"
---@field pos? Vec2
---@field scale? Vec2
---@field rot? number
---@field alpha? number
---@field color? integer
local VisualTransformOpts = {}

---fire and forget particle, removed after `timeout`
---@class ParticleArgs
---@field sprite Sprite | Anim
---@field pos Vec2
---@field timeout integer lifetime in ticks
---@field movement? MoveParams
---@field color? integer initial RGBA tint
---@field color_end? integer target RGBA tint at end of lifetime
---@field scale? number | Vec2 initial scale (default 1.0)
---@field scale_end? number | Vec2 target scale at end of lifetime
---@field alpha? number initial opacity 0..1 (default 1.0)
---@field alpha_end? number target opacity (default 0.0)
---@field rot? number initial rotation (rads)
---@field ang_speed? number spin rate (rad/tick)
---@field blend? BlendMode default "add"
---@field layer? DrawLayer default "particle"
---@field required? boolean keep visible even on "minimal particles" setting (default false)
---@field task? fun(p: VisualSprite) task bound to this particle
local ParticleArgs = {}

---@class SpriteSpawnArgs
---@field sprite Sprite | Anim
---@field pos Vec2
---@field movement? MoveParams
---@field scale? number | Vec2 default 1.0
---@field rot? number default 0
---@field ang_speed? number default 0
---@field color? integer RGBA tint (default white)
---@field alpha? number 0..1 (default 1.0)
---@field blend? BlendMode default "alpha"
---@field layer? DrawLayer default "overlay"
---@field visible? boolean default true
---@field timeout? integer optional auto-remove after N ticks
---@field task? fun(spr: VisualSprite) optional coroutine auto-bound to this sprite
local SpriteSpawnArgs = {}

---@class VisualSprite
---@field pos Vec2
---@field scale Vec2
---@field rot number
---@field ang_speed number
---@field color integer
---@field alpha number
---@field visible boolean
---@field events VisualEvents
local VisualSprite = {}

---@param sprite Sprite | Anim
function VisualSprite:set_sprite(sprite) end

---@param move MoveParams
function VisualSprite:set_movement(move) end

---@param opts VisualTransformOpts
---@return Task
function VisualSprite:transform(opts) end

function VisualSprite:show() end
function VisualSprite:hide() end
function VisualSprite:kill() end

---@return boolean
function VisualSprite:is_alive() end

---@class TextSpawnArgs
---@field text string
---@field font Font
---@field pos Vec2
---@field size? number font size override
---@field align? TextAlign default "left"
---@field color? integer RGBA color
---@field outline_color? integer RGBA outline color
---@field outline_size? number outline thickness
---@field alpha? number 0..1 (default 1.0)
---@field scale? number | Vec2 default 1.0
---@field rot? number default 0
---@field layer? DrawLayer default "ui"
---@field visible? boolean default true
---@field timeout? integer remove after N ticks
---@field task? fun(txt: VisualText) task bound to this text
local TextSpawnArgs = {}

---@class VisualText
---@field pos Vec2
---@field scale Vec2
---@field rot number
---@field color integer
---@field alpha number
---@field visible boolean
---@field events VisualEvents
local VisualText = {}

---@param text string
function VisualText:set_text(text) end

---@param opts VisualTransformOpts
---@return Task
function VisualText:transform(opts) end

function VisualText:show() end
function VisualText:hide() end
function VisualText:kill() end

---@return boolean
function VisualText:is_alive() end

---@param args ParticleArgs
---@return VisualSprite
function Stage:spawn_particle(args) end

---@param count integer
---@param spawner fun(n: integer): ParticleArgs
---@return VisualSprite[]
function Stage:spawn_particle_n(count, spawner) end

---@param args SpriteSpawnArgs
---@return VisualSprite
function Stage:spawn_sprite(args) end

---@param args TextSpawnArgs
---@return VisualText
function Stage:spawn_text(args) end

---@class ModSpriteEntry
---@field name string sprite ID
---@field file string path to image file in mod package
local ModSpriteEntry = {}

---@class ModAtlasSpriteEntry
---@field name string sprite ID
---@field x integer source rect X in pixels
---@field y integer source rect Y in pixels
---@field w integer source rect width in pixels
---@field h integer source rect height in pixels
local ModAtlasSpriteEntry = {}

---@class ModAtlasEntry
---@field file string path to spritesheet image in mod package
---@field sprites ModAtlasSpriteEntry[] sprite regions in this atlas
local ModAtlasEntry = {}

---@class ModAnimEntry
---@field name string anim ID
---@field delay integer[] frame duration in ticks, uses `<name>.N` by default
---@field frames? string[] explicit list of sprite IDs
---@field loop? boolean loop animation (default true)
local ModAnimEntry = {}

---@class ModFontEntry
---@field name string font ID
---@field file string path to TTF/OTF font file in mod package
---@field size? integer pixel size
local ModFontEntry = {}

---@class ModBGMEntry
---@field name string BGM ID
---@field file string path to audio file in mod package
---@field title? string lang key for BGM banner / Music Room
---@field desc? string lang key for Music Room description
---@field artist? string lang key for track artist
---@field loop_start? number loop start point in seconds
---@field loop_end? number loop end point in seconds (default is the track end)
---@field volume? number base gain multiplier 0..1 (default 1.0)
local ModBGMEntry = {}

---@class ModSFXEntry
---@field name string SFX ID
---@field file string path to audio file in mod package
---@field volume? number base gain multiplier 0..1 (default 1.0)
---@field cooldown? integer min ticks between triggers
---@field loop? boolean mark as loopable for `kawa.sfx_play_loop(name)`
local ModSFXEntry = {}

---table returned by `modconfig.lua` at the root of a mod package
---@class ModConfig
---@field id string unique mod namespace ID
---@field author string mod author name
---@field name string lang key for mod display name
---@field version string optional mod version string
---@field desc? string lang key for mod description
---@field entrypoint? string main Lua script path (default "main.lua")
---@field lang_dir? string directory containing `.lang` files (default "lang")
---@field sprites? ModSpriteEntry[] standalone sprite images
---@field atlases? ModAtlasEntry[] spritesheet atlases
---@field anims? ModAnimEntry[] sprite animations
---@field fonts? ModFontEntry[] TTF/OTF fonts
---@field bgm? ModBGMEntry[] background music tracks
---@field sfx? ModSFXEntry[] sound effects
local ModConfig = {}

---@class DrawSpriteOpts
---@field pos Vec2
---@field scale? number | Vec2 default 1.0
---@field rot? number default 0 (rads)
---@field color? integer RGBA tint (default white)
---@field alpha? number 0..1 (default 1.0)
---@field blend? BlendMode default "alpha"
local DrawSpriteOpts = {}

---@class DrawRectOpts
---@field pos Vec2 center position
---@field size Vec2 width and height
---@field rot? number default 0 (rads)
---@field color integer RGBA color
---@field alpha? number 0..1 (default 1.0)
---@field blend? BlendMode default "alpha"
local DrawRectOpts = {}

---@class DrawTextOpts
---@field text string
---@field font Font
---@field pos Vec2
---@field size? number font size override
---@field align? TextAlign default "left"
---@field color? integer RGBA color
---@field outline_color? integer RGBA outline color
---@field outline_size? number outline thickness
---@field alpha? number 0..1 (default 1.0)
---@field scale? number | Vec2 default 1.0
---@field rot? number default 0 (rads)
local DrawTextOpts = {}

---immediate mode sprite draw, valid inside render hooks: draw_box, draw_card, spell bg
---@param sprite Sprite | Anim | string handle or sprite id
---@param opts DrawSpriteOpts
function kawa.draw_sprite(sprite, opts) end

---immediate mode filled rect draw, valid inside render hooks: draw_box, draw_card, spell bg
---@param opts DrawRectOpts
function kawa.draw_rect(opts) end

---immediate mode text draw, valid inside render hooks: draw_box, draw_card, spell bg
---@param opts DrawTextOpts
function kawa.draw_text(opts) end
