local kawa = _G.kawa

function star_danmaku(xpos, ypos, n)
  local dir_x = 10*math.cos(2*math.pi*n/16)
  local dir_y = 10*math.sin(2*math.pi*n/16)
  return {
    sprite = kawa.find_sprite("base:star_med"), -- use the builtin star_med sprite
    pos = { x = xpos, y = ypos },
    ang_sped = 2*math.pi,
    movement = kawa.ent_move_linear(dir_x, dir_y),
    color = kawa.color_rgb(255, 0, 0, 255),
  }
end

kawa.register_enemy("dumb_fairy", {
  sprite = kawa.find_anim("fairy_idle"),
  state_handler = function(enemy, stage, pos)
    enemy.pos.x = pos.x
    enemy.pos.y = pos.y
    kawa.spawn_subtask(function()
      while (true) do
        stage:spawn_proj_n(32, function(n)
          return star_danmaku(enemy.pos.x, enemy.pos.y, n)
        end)
        kawa.task_wait_secs(1)
      end
    end)
    kawa.task_wait_secs(5)
    enemy.movement = kawa.ent_move_linear(0, -4)
    kawa.task_stall() -- wait until the fairy dies
  end,
})

kawa.register_boss("reimu", {
  name = "boss.reimu.name",
  desc = "boss.reimu.desc",
  sprite = kawa.find_sprite("reimu"),
  state_handle = function(boss, stage, pos)
    -- TODO
  end,
})

local function marisa_spell_a(player, stage)
  local marisa_shot = kawa.find_sprite("marisa_shot_a")
  local xpos = player.xpos
  local ypos = player.ypos
  local shot_speed = 5
  for i = 1, 5 do
    stage:spawn_shot_n(16, function(n)
      local px = xpos - (8 + n)
      return {
        sprite = marisa_shot,
        pos = { x = px, y = ypos },
        movement = kawa.ent_move_linear(0, shot_speed),
        damage = 10,
        size = 1,
        color = kawa.color_rgb(255, 0, 0, 127),
      }
    end)
    kawa.coro_yield_ticks(20)
  end
end

local function marisa_shot_a(player, stage)
  local marisa_shot = kawa.find_sprite("marisa_shot_a")
  local xpos = player.xpos
  local ypos = player.ypos
  local shot_speed = 10
  stage:spawn_shot_n(4, function(n)
    local px = xpos - (2 + n)*player.focus_delta
    return {
      sprite = marisa_shot,
      pos = { x = px, y = ypos },
      movement = kawa.ent_move_linear(0, shot_speed),
      damage = 2,
      size = 1,
      color = kawa.color_rgb(0, 255, 0, 127),
    }
  end)
end

kawa.register_player_character("marisa", {
  name = "player.marisa.name",
  desc = "player.marisa.desc",
  shots = {
    {
      name = "spell.marisa_a.name",
      desc = "spell.marisa_b.desc",
      spell = marisa_spell_a,
      shot = marisa_shot_a,
    },
  },
})

local function boss_dialog(on_pause, on_resume)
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
  reimu:shake(6, 15)
  dlg:show_card(kawa.translate("boss.cirno.name"), kawa.translate("boss.cirno.desc"), remu)
  dlg:say(kawa.translate("stage0.dialog5"), remu)

  dlg:say(kawa.translate("stage0.dialog6"), mari)
  dlg:close()
end

local stage0 = kawa.register_stage("test_stage", {
  name = "stage0.name",
  desc = "stage0.desc",
  timeline = function(stage)
    kawa.task_wait_secs(1)
    --kawa.bgm_play("test_bgm")

    local function spawn_fairy(x, y)
      stage:spawn_enemy("dumb_fairy", stage, { x = x, y = y })
    end

    kawa.spawn_delayed_task(0, function() spawn_fairy(-100, -200) end)
    kawa.spawn_delayed_task(30, function() spawn_fairy(100, -200) end)
    kawa.task_wait_secs(2)

    local boss = stage:spawn_boss("reimu", stage, { x = 0, y = -200 })

    local dlg_resume = kawa.event_create()
    local dlg_paused = kawa.event_create()
    local dialog = kawa.spawn_subtask(boss_dialog, dlg_resume, dlg_paused)
    kawa.task_wait_once(dlg_paused)

    boss:engage()
    local _, fight_ticks = kawa.task_wait_once(boss.events.defeated)
    kawa.log_info(string.format("Boss defeated in %i ticks", fight_ticks))

    dlg_resume:signal()
    kawa.task_wait_other(dialog)
  end,
})

kawa.register_story("test_story", {
  name = "story.name",
  desc = "story.desc",
  stages = { stage0 },
})
