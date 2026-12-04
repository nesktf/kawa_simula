local kawa = _G.kawa

local _M = {}

function _M.star_danmaku(xpos, ypos)
  return function(n)
    return {
      sprite = kawa.find_sprite("base:star_med"), -- use the builtin star_med sprite
      pos = { x = xpos, y = ypos },
      ang_speed = 2*math.pi,
      movement = kawa.ent_move_linear(kawa.polar(10, 2*math.pi*n/16)),
      color = kawa.color_rgb(255, 0, 0, 255),
    }
  end
end

return _M
