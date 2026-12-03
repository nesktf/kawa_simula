local kawa = _G.kawa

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
    kawa.task_wait(20)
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

