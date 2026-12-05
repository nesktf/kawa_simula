local kawa = _G.kawa

local function marisa_shot_a(player, stage)
  local spr = kawa.find_sprite("marisa_shot_a")
  stage:spawn_shot_n(4, function(n)
    local offset = (n - 2.5) * (16 - 10 * player.focus_delta)
    return {
      sprite = spr,
      pos = { x = player.pos.x + offset, y = player.pos.y },
      movement = kawa.ent_move_linear(0, -14),
      damage = 2,
      color = kawa.color_rgb(0, 255, 0, 127),
    }
  end)
  kawa.task_wait(4) -- fire rate: every 4 ticks while holding shoot
end

local function marisa_bomb_a(player, stage)
  local spr = kawa.find_sprite("marisa_shot_a")
  for _ = 1, 5 do
    stage:clear_projs({ pos = player.pos, radius = 140, to_items = true })
    stage:spawn_shot_n(16, function(n)
      return {
        sprite = spr,
        pos = { x = player.pos.x + (n - 8.5) * 10, y = player.pos.y },
        movement = kawa.ent_move_linear(0, -10),
        damage = 10,
        color = kawa.color_rgb(255, 0, 0, 127),
      }
    end)
    kawa.task_wait(20)
  end
end

kawa.register_player("marisa", {
  name = "player.marisa.name",
  desc = "player.marisa.desc",
  portrait = kawa.find_sprite("marisa_p"),
  anims = {
    idle = kawa.find_anim("marisa_idle"),
    left = kawa.find_anim("marisa_left"),
    right = kawa.find_anim("marisa_right"),
  },
  stats = {
    speed = 5.0,
    focus_speed = 2.2,
    hitbox = 2.5,
  },
  shots = {
    {
      id = "marisa_a",
      name = "spell.marisa_a.name",
      desc = "spell.marisa_b.desc",
      spell_name = "spell.marisa_a.name",
      bomb = marisa_bomb_a,
      shot = marisa_shot_a,
    },
  },
})

