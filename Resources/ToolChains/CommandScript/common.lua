-- Write common functions here to allow sharing code between different toolchain scripts

local source = debug.getinfo(1, "S").source
scriptPath = source:sub(2):match("^(.*[\\/])") or ""

package.path = scriptPath .. "?.lua;" .. package.path

function Quote(Value)
    return '"' .. tostring(Value):gsub('"', '\\"') .. '"'
end