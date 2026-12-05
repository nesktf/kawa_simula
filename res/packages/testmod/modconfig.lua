local kawa = _G.kawa

---@type ModConfig
return {
  id = "kawa_testmod", -- required
  author = "Kawa Simula", -- required
  version = "0.1.0", -- required
  name = "meta.mod_name", -- required, key in lang file
  desc = "meta.mod_desc", -- optional, key in lang file
  entrypoint = "main.lua", -- optional, uses "main.lua" by default
  lang_dir = "lang", -- optional, uses "lang" by default

  -- optional, add sprite images here
  sprites = {
    {
      file = "assets/marisa_p.png",
      name = "marisa_p",
    },
    {
      file = "assets/reimu_p.png",
      name = "reimu_p",
    },
    {
      file = "assets/cirno_p.png",
      name = "cirno_p",
    },
  },

  -- optional, add fonts here
  fonts = {
    {
      name = "IzayoiMonospaced",
      file = "assets/IzayoiMonospaced.ttf",
    }
  },

  -- optional, to add sprites from an existing sprite atlas
  atlases = {
    {
      file = "assets/enemies.png",
      sprites = {
        {
          name = "fairy_idle.0", -- kawa.find_sprite("fairy_idle.0")
          x = 0,   y = 0,
          w = 32,  h = 32,
        },
        {
          name = "fairy_idle.1", -- kawa.find_sprite("fairy_idle.1")
          x = 32,  y = 0,
          w = 32,  h = 32,
        },
        {
          name = "fairy_idle.2", -- kawa.find_sprite("fairy_idle.2")
          x = 64,  y = 0,
          w = 32,  h = 32,
        },
        {
          name = "fairy_left.0", -- kawa.find_sprite("fairy_left.0")
          x = 0,   y = 32,
          w = 32,  h = 32,
        },
        {
          name = "fairy_left.1", -- kawa.find_sprite("fairy_left.1")
          x = 32,  y = 32,
          w = 32,  h = 32,
        },
        {
          name = "fairy_left.2", -- kawa.find_sprite("fairy_left.2")
          x = 64,  y = 32,
          w = 32,  h = 32,
        },
        {
          name = "fairy_left.3", -- kawa.find_sprite("fairy_left.3")
          x = 96,  y = 32,
          w = 32,  h = 32,
        },
        {
          name = "fairy_right.0", -- kawa.find_sprite("fairy_right.0")
          x = 128, y = 32,
          w = 32,  h = 32,
        },
        {
          name = "fairy_right.1", -- kawa.find_sprite("fairy_right.1")
          x = 160, y = 32,
          w = 32,  h = 32,
        },
        {
          name = "fairy_right.2", -- kawa.find_sprite("fairy_right.2")
          x = 192, y = 32,
          w = 32,  h = 32,
        },
        {
          name = "fairy_right.3", -- kawa.find_sprite("fairy_right.3")
          x = 224, y = 32,
          w = 32,  h = 32,
        },
      },
    },
  },

  -- optional, to define sprite animations
  anims = {
    {
      name = "fairy_idle", -- kawa.find_anim("fairy_idle")
      delay = { 5, 5, 5, }, -- maps to fairy_idle.0, fairy_idle.1, fairy_idle.2
    },
    {
      name = "fairy_left",
      delay = { 5, 5, 5, 5, },
    },
    {
      name = "fairy_right",
      delay = { 5, 5, 5, 5, },
    },
  },

  bgm = {
    {
      name = "test_bgm",
      file = "assets/th128_boss.ogg",
      title = "bgm.title",      -- optional lang key (for BGM banner / Music Room)
      desc = "bgm.desc",        -- optional lang key (for the Music Room)
      artist = "bgm.artist",    -- optional lang key
    },
  },
}
