-- SPDX-License-Identifier: MIT
-- Run from the repository root: luajit tools/test_live_reload.lua
local object_version, background_version, changed = 1, 1, {}
engine = {
    data_changed = function(path) local result = changed[path]; changed[path] = nil; return result end,
    read_object_data = function()
        if object_version == 0 then error("broken object") end
        return {frames = {[0] = {wait = object_version}}, movement = {walking_speed = object_version}, sheets = {}}
    end,
    read_background_data = function()
        if background_version == 0 then error("broken background") end
        return {width = background_version * 1000, layers = {}}
    end,
}
local objects = assert(loadfile("scripts/base/game/object_data.lua"))()
local background_chunk = assert(loadfile("scripts/base/game/background.lua"))
local original_require = require
require = function(name)
    if name == "base/game/constants" then
        return {screen = {width = 800}, combo_indices = {}, combo_states = {}, facings = {}, fusion_states = {},
            input = {}, points = {}, teams = {}, weapon_holder_codes = {}, opoint_facing_modes = {},
            catch_direction_controls = {}}
    end
    return original_require(name)
end
local backgrounds = background_chunk()
local object = objects.load("data/test.dat")
local item = assert(loadfile("scripts/base/game/item.lua"))()
local record = item.record({id = 1, kind = 0}, object)
local frames, movement = object.frames, object.movement
local background = backgrounds.load("bg/test.dat")
object_version, background_version = 2, 2
changed["data/test.dat"], changed["bg/test.dat"] = true, true
objects.reload(); backgrounds.reload()
assert(background.width == 2000 and objects.revision == 1)
assert(object.frames == frames and frames[0].wait == 2 and record.frame(0).wait == 2 and movement.walking_speed == 2)
object_version, background_version = 0, 0
changed["data/test.dat"], changed["bg/test.dat"] = true, true
objects.reload(); backgrounds.reload()
assert(frames[0].wait == 2 and background.width == 2000 and objects.revision == 1)
print("live reload swap and failed-parse retention passed")
