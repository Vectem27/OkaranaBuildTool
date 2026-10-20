--[[ 
    InputExample = {
        SourceOs = "Linux";
        SourceArchitecture = "X86_64";

        TargetOs = "Linux";
        TargetArchitecture = "X86_64";
        TargetEnv = "GNU";
        TargetCpu = "";

        TargetLang = "C";
    }
]]

local source = debug.getinfo(1, "S").source
local scriptPath = source:sub(2):match("^(.*[\\/])") or ""

package.path = scriptPath .. "?.lua;" .. package.path

function GetDefaultToolchain(Inputs)

    if Inputs.TargetOs == "Windows" then
        local msvc = require("Selection.msvc")

        if msvc.CanSelectToolChain(Inputs) then
            return "msvc"
        end

        return "clang"
    else
        return "clang"
    end

    return ""
end