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
saved.options.game_folders = {"/mods/A", "/mods/B", "/mods/A", "", 42,
    "/mods/C", "/mods/D", "/mods/E", "/mods/F", "/mods/G", "/mods/H", "/mods/I"}
values = options.load()
assert(#values.game_folders == 8 and values.game_folders[1] == "/mods/A" and values.game_folders[8] == "/mods/H")
table.remove(values.game_folders, 2)
assert(options.save(values))
assert(saved.options.game_folders[2] == "/mods/C")
options.remember(values, "/mods/H")
assert(values.game_folders[1] == "/mods/H" and #values.game_folders == 7)
options.remember(values, "/mods/new")
assert(options.save(values) and saved.options.game_folders[1] == "/mods/new")
values = options.current()
values.game_folders[1] = "changed"
assert(options.current().game_folders[1] == "/mods/new")
print("game folder options persistence passed")
