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
    local clang_gnu = require("Selection.clang-gnu")
    local clang_llvm = require("Selection.clang-llvm")
    local gcc_gnu = require("Selection.gcc-gnu")

    if Inputs.TargetOs == "Windows" then
        local msvc = require("Selection.msvc")

        if msvc.CanSelectToolChain(Inputs) then
            return "msvc"
        end

        if clang_llvm.CanSelectToolChain(Inputs) then
            return "clang-llvm"
        end

        if clang_gnu.CanSelectToolChain(Inputs) then
            return "clang-gnu"
        end
    else
        if clang_llvm.CanSelectToolChain(Inputs) then
            return "clang-llvm"
        end

        if clang_gnu.CanSelectToolChain(Inputs) then
            return "clang-gnu"
        end
    end

    return "n"
end