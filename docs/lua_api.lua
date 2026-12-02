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


---@class TaskEvents
---@field finished Event signaled/cancelled when the task exits/is aborted
local TaskEvents = {}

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
---@return WaitStatus status, integer, ticks_waited, ...
function kawa.task_wait_for(event, timeout) end

---same as task_wait_event but returns immediately with if already signaled
---@param event Event
---@param timeout? integer
---@return WaitStatus status, integer ticks_waited, ...
function kawa.task_wait_once(event, timeout) end

---wait for `event`. cancel the current task if the event is cancelled.
---@param event Event
---@¶eturn integer ticks_waited, ...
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
