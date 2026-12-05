local kawa = _G.kawa

local pattern = require("pattern")

local function spell_task(boss, atk)
  local stage = kawa.current_stage()

  local laser0 = kawa.spawn_subtask(function()
    while (true) do
      stage:spawn_laser_line {
        pos = boss.pos,
        target = kawa.polar(1000, math.pi/2),
        width = 16,
        charge_ticks = 45,
        duration_ticks = 180,
        color = kawa.color_rgb(255, 80, 120, 255),
        task = function(laser)
          kawa.task_wait_once(laser.events.activated)
          for i = 1, 90 do
            laser:set_pos_angle(boss.pos, math.pi/2 + i*0.015)
            kawa.task_yield()
          end
        end,
      }
      kawa.task_wait(120)
    end
  end)

  local laser1 = kawa.spawn_subtask(function()
    while(true) do
      stage:spawn_laser_curvy {
        pos = boss.pos,
        movement = kawa.ent_move_linear(kawa.polar(5, math.pi/2)),
        length_ticks = 40,
        duration_ticks = 160,
        width = 12,
        color = kawa.color_rgb(100, 180, 255, 255),
        task = function(laser)
          kawa.task_wait(40)
          laser:set_movement(kawa.ent_move_linear(kawa.polar(5, 0)))
        end,
      }
      kawa.task_wait(120)
    end
  end)

  while (true) do
    boss:wander(80)
    stage:spawn_proj_n(32, pattern.star_danmaku(boss.pos.x, boss.pos.y))
    kawa.task_wait(30)
  end
end

local fantasy_seal = kawa.register_spellcard("reimu_fantasy_seal", {
  boss = "reimu",
  stage = "test_stage",
  hp = function()
    return kawa.difficulty_value(20000, 25000, 30000, 35000)
  end,
  bgm = "test_bgm",
  name = {
    easy = "spell.reimu.name",
    normal = "spell.reimu.name",
    hard = "spell.reimu.name",
    lunatic = "spell.reimu.name",
  },
  difficulties = { "normal", "hard", "lunatic", },
  timeout = 50,
  task = spell_task,
})

kawa.register_boss("reimu", {
  name = "boss.reimu.name",
  desc = "boss.reimu.desc",
  sprite = kawa.find_sprite("reimu"),
  portrait = kawa.find_sprite("reimu_p"),
  shot_hitbox = 10,
  hurt_hitbox = 10,
  setup = function(boss, stage, pos)
    boss.pos.x = pos.x
    boss.pos.y = pos.y
    boss:enqueue_nonspell{
      hp = kawa.difficulty_value(20000, 25000, 30000, 35000),
      timeout = 30,
      task = function(b, atk)
        local stage = kawa.current_stage()
        while (true) do
          b:wander(80)
          stage:spawn_proj_n(32, pattern.star_danmaku(b.pos.x, b.pos.y))
          kawa.task_wait_secs(1)
        end
      end,
    }
    boss:enqueue_spell(fantasy_seal)
  end,
})
