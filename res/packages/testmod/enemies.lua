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

    kawa.spawn_subtask(function()
      while(true) do
        stage:spawn_laser_parametric{
          pos = enemy.pos,
          rule = kawa.laser_rule_sine({x = 0, y = 5}, {x = 25, y = 0}, 2*math.pi),
          timespan = 100,
          duration_ticks = 120,
          width = 10,
          color = kawa.color_rgb(255, 0, 0),
        }
        kawa.task_wait(20)
      end
    end)
    kawa.task_wait_secs(5)
    enemy:set_movement(kawa.ent_move_linear(0, -4))
  end,
})
