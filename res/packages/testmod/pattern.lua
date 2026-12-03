local kawa = _G.kawa

local _M = {}

function _M.star_danmaku(xpos, ypos)
  return function(n)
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
end

return _M
