local kawa = _G.kawa

function star_danmaku(xpos, ypos, n)
  local dir_x = 10*math.cos(2*math.pi*n/16)
  local dir_y = 10*math.sin(2*math.pi*n/16)
  return {
    sprite = kawa.find_sprite("base:star_med"), -- use the builtin star_med sprite
    pos = { x = xpos, y = ypos },
    ang_sped = 2*math.pi,
    movement = kawa.ent_move_linear(dir_x, dir_y),
    color = 0xFF0000, -- red, 100% opacity
  }
end

local fairy_handler(enemy, stage)
  -- runs until the fairy dies
  while (true) do
    local xpos = enemy.xpos
    local ypos = enemy.xpos
    stage:spawn_proj_n(32, function(n)
      return star_danmaku(xpos, ypos, n)
    end)
    kawa.yield_secs(1)
  end
end

kawa.register_enemy("dumb_fairy", {
  anim = kawa.find_anim("fairy_idle"),
  state_handler = fairy_handler,
})

local boss_handler(boss, stage)
  -- TODO
end

kawa.register_boss("reimu", {
  name = "boss.reimu.name",
  desc = "boss.reimu.desc",
  sprite = kawa.find_sprite("reimu"),
  state_handle = boss_handler,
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
        color = 0xFF00007F, -- red, 50% transparent 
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
      color = 0x00FF007F, -- green, 50% transparent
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

local function stage_timeline(stage)
  kawa.coro_yield_secs(1)
  kata.bgm_play("test_bgm")
  kawa.log_info("Stage start!")

  stage:spawn_enemy("dumb_fairy", {
    pos = { x = -100, y = -200 },
  })
  stage:spawn_enemy("dumb_fairy", {
    pos = { x = 100, y = -200 },
  })
  stage.coro_yield_secs(2)

  local boss = stage:spawn_boss("reimu", {
    pos = { x = 0, y = -200 },
  })

  local dialog_timeline = kawa.coro_create(function()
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
  end)

  kawa.coro_wait(dialog_timeline)
  kawa.coro_wait(boss:start_attack())
  kawa.coro_wait(dialog_timeline)
end


local stage0 = kawa.register_stage("test_stage", {
  name = "stage0.name",
  desc = "stage0.desc",
  timeline = stage_timeline,
})

kawa.register_story("test_story", {
  name = "story.name",
  desc = "story.desc",
  stages = { stage0 },
})
