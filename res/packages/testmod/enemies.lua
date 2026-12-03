local kawa = _G.kawa

local pattern = require("pattern")

kawa.register_enemy("dumb_fairy", {
  sprite = kawa.find_anim("fairy_idle"),
  task = function(enemy, stage, pos)
    enemy.pos.x = pos.x
    enemy.pos.y = pos.y
    kawa.spawn_subtask(function()
      while (true) do
        stage:spawn_proj_n(32, pattern.star_danmaku(enemy.pos.x, enemy.pos.y))
        kawa.task_wait_secs(1)
      end
    end)
    kawa.task_wait_secs(5)
    enemy:set_movement(kawa.ent_move_linear(0, -4))
    kawa.task_stall() -- wait until the fairy dies
  end,
})
