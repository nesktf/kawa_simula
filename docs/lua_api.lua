-- Annotations in LuaLS format
-- The entire engine Lua API is defined based on this

---@class kawa
kawa = {}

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
function kawa.event_create() end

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
---@param secs integer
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

---@class BossEvents
---@field defeated Event
---@field attack_started Event
---@field attack_finished Event
local BossEvents = {}

---@class BossAttackEvents
---@field initiated Event
---@field started Event
---@field finished Event
---@field completed Event
local BossAttackEvents = {}

---@class EnemyEvents
---@field killed Event
local EnemyEvents = {}

---@class LaserEvents
---@field killed Event
local LaserEvents = {}

---@class ProjectileEvents 
---@field killed Event
local ProjectileEvents = {}

---@class StageEvents
---@field input_confirm Event
---@field player_death Event
---@field player_bomb Event
---@field pause Event
---@field resume Event
local StageEvents = {}

---@class Stage
local Stage = {}

---returns the current stage handle
---@return Stage
function kawa.current_stage() end

---@class Enemy
local Enemy = {}

---spawns an enemy registered by the id `id`.
---if no namespace is provided it defaults to the mod namespace
---@param id string
---@param ... any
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


---@alias Easing
---| "linear"
---| "in_quad" | "out_quad" | "in_out_quad"
---| "in_cubic" | "out_cubic" | "in_out_cubic"
---| "in_sine" | "out_sine" | "in_out_sine"
---| "in_back" | "out_back" | "in_out_back"

---@alias DialogSide "left" | "right"

---@alias PortraitTransition "instant" | "crossfade" | "slide"

---@class Vec2
---@field x number
---@field y number
local Vec2 = {}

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
---@field draw_card? fun(dialog: Dialog, text: string, subtitle string, side: DialogSide, alpha: number) custom card renderer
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
function DialogActor:scale_to(x, y, ticks, easing) end


---shake the actor. non-blocking, returns a Task.
---@param intensity number
---@param ticks integer
---@return Task
function DialogActor:shake(intensity, ticks) end

---remove the actor
function DialogActor::remove() end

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
