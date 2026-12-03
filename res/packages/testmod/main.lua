local kawa = _G.kawa

local function boss_dialog(on_resume, on_pause)
  local dlg = kawa.dialog_begin()
  local mari = dlg:add_actor{
    side = "left",
    sprite = kawa.find_sprite("marisa_p"),
    scale = { x = -1, y = 1 },
  }
  local remu = dlg:add_actor {
    side = "right",
    sprite = kawa.find_sprite("reimu_p"),
    visible = false,
  }

  dlg:say(kawa.translate("stage0.dialog1"), mari)

  remu:show()
  dlg:show_card(kawa.translate("boss.reimu.name"), kawa.translate("boss.reimu.desc"))
  dlg:say(kawa.translate("stage0.dialog2"), remu)
  dlg:say(kawa.translate("stage0.dialog3"), mari)

  dlg:hide()
  on_pause:signal()
  kawa.task_wait_for(on_resume)
  dlg:show()

  dlg:say(kawa.translate("stage0.dialog4"), mari)
  remu:set_sprite(kawa.find_sprite("cirno_p"), "crossfade", 10)
  remu:shake(6, 15)
  dlg:show_card(kawa.translate("boss.cirno.name"), kawa.translate("boss.cirno.desc"))
  dlg:say(kawa.translate("stage0.dialog5"), remu)

  dlg:say(kawa.translate("stage0.dialog6"), mari)
  dlg:close()
end

local function stage_timeline(stage)
  kawa.task_wait_secs(1)
  --kawa.bgm_play("test_bgm")

  local function spawn_fairy(x, y)
    stage:spawn_enemy("dumb_fairy", stage, { x = x, y = y })
  end

  kawa.spawn_delayed_task(0, function() spawn_fairy(-100, -200) end)
  kawa.spawn_delayed_task(30, function() spawn_fairy(100, -200) end)
  kawa.task_wait_secs(2)

  local boss = stage:spawn_boss("reimu", { x = 0, y = -200 })

  local dlg_resume = kawa.create_event()
  local dlg_paused = kawa.create_event()
  local dialog = kawa.spawn_subtask(boss_dialog, dlg_resume, dlg_paused)
  kawa.task_wait_once(dlg_paused)

  boss:engage()
  local _, fight_ticks = kawa.task_wait_once(boss.events.defeated)
  kawa.log_info(string.format("Boss defeated in %i ticks", fight_ticks))

  dlg_resume:signal()
  kawa.task_wait_other(dialog)
end

do
  require("enemies")
  require("boss")
  require("player")

  local stage = kawa.register_stage("test_stage", {
    id = "test_stage",
    name = "stage0.name",
    desc = "stage0.desc",
    timeline = stage_timeline,
  })
  kawa.register_story("test_story", {
    name = "story.name",
    desc = "story.desc",
    stages = { stage },
  })
end
