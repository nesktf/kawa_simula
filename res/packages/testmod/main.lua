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

local function boss_dialog(stage)
  -- TODO: define API for this
  local focused = 0xFFFFFFFF
  local unfocused = 0xFFFFFF7F
  local portraits = {
    stage:spawn_sprite {
      sprite = kawa.find_sprite("marisa_p"),
      pos = { x = -100, y = 0 },
      scale = { x = -1, y = 1 }, -- flip horizontally
      color = focused,
    },
    stage:spawn_sprite {
      sprite = kawa.find_sprite("reimu_p"),
      pos = { x = 100, y = 0 },
      color = unfocused,
    },
  }

  local txt = kawa:spawn_text {
    text = kawa.translate("stage0.dialog1"),
    font = kawa.find_font("IzayoiMonospaced"),
    pos = { x = 0, y = -100 },
  }
  local bubble = stage:spawn_sprite {
    sprite = kawa.find_sprite("dialog_bg"),
    pos = { x = 0, y = -100 },
  }
  kawa.coro_wait_event("input_next", kawa.secs_to_ticks(5))

  txt:set_text(kawa.translate("stage0.dialog2"))
  portraits[1].color = unfocused
  portraits[2].color = focused
  kawa.coro_wait_event("input_next", kawa.secs_to_ticks(5))

  txt:set_text(kawa.translate("stage0.dialog3"))
  portraits[1].color = focused
  portraits[2].color = unfocused
  kawa.coro_wait_event("input_next", kawa.secs_to_ticks(5))

  txt:hide()
  bubble:hide()
  portraits[1]:hide()
  portraits[2]:hide()
  kawa.coro_yield()

  txt:set_text(kawa.translate("stage0.dialog4"))
  portraits[1].color = focused
  portraits[2].color = unfocused
  txt:show()
  bubble:show()
  portraits[1]:show()
  portraits[2]:show()
  kawa.coro_wait_event("input_next", kawa.secs_to_ticks(5))

  txt:set_text(kawa.translate("stage0.dialog5"))
  portraits[2]:set_sprite(kawa.find_sprite("cirno_p"))
  portraits[1].color = unfocused
  portraits[2].color = focused
  kawa.coro_wait_event("input_next", kawa.secs_to_ticks(5))

  txt:set_text(kawa.translate("stage0.dialog6"))
  portraits[1].color = focused
  portraits[2].color = unfocused
  kawa.coro_wait_event("input_next", kawa.secs_to_ticks(5))

  txt:kill()
  bubble:kill()
  portraits[1]:kill()
  portraits[2]:kill()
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
    local dialog = kawa.spawn_subtask(boss_dialog)
    kawa.task_wait_for(dialog, stage)

    boss:engage()
    local _, fight_ticks = kawa.task_wait_once(boss.events.defeated)
    kawa.log_info(string.format("Boss defeated in %i ticks", fight_ticks))
    kawa.task_wait_for(dialog, stage)
  end,
})

kawa.register_story("test_story", {
  name = "story.name",
  desc = "story.desc",
  stages = { stage0 },
})
