local kawa = _G.kawa

local pattern = require("pattern")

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
  task = function(boss, atk)
    local stage = kawa.current_stage()
    while (true) do
      stage:spawn_proj_n(32, pattern.star_danmaku(boss.pos.x, boss.pos.y))
      kawa.task_wait(30)
    end
  end,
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
