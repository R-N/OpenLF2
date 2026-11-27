-- SPDX-License-Identifier: MIT
-- Run from the repository root: luajit tools/test_game_folder_options.lua
local saved = {version = 1, options = {game_folder = "/mods/Combined Effort", reload_data = true}}
engine = {read_settings = function() return saved end, write_settings = function(value) saved = value; return true end}
local original_require = require
require = function(name)
    if name == "base/game/unlock" then return {flags = {}} end
    if name == "base/i18n/i18n" then return {is_language = function(value) return value == "default" end, use = function() end} end
    return original_require(name)
end
local options = assert(loadfile("scripts/base/game/options.lua"))()
local values = options.load()
assert(values.game_folder == "/mods/Combined Effort" and values.reload_data)
values.game_folder, values.reload_data = "", false
assert(options.save(values))
assert(saved.options.game_folder == "" and saved.options.reload_data == false)
saved.options.game_folder, saved.options.reload_data = 42, "yes"
values = options.load()
assert(values.game_folder == "" and not values.reload_data)
print("game folder options persistence passed")
