--[[
    InputExample = {
        SourceOs = "Windows";
        SourceArchitecture = "X86_64";

        TargetOs = "Windows";
        TargetArchitecture = "X86_64";
        TargetEnv = "MSVC";
        TargetCpu = "";

        TargetLang = "C/CPP"; -- ("LINK" for the link toolchain)
    }
]]

local function IsCommandAvailable(Command)
    local isWindows = os.getenv("OS") == "Windows_NT"
    local nullDevice = isWindows and "NUL" or "/dev/null"
    local success, exitType, exitCode = os.execute(
        Command .. " > " .. nullDevice .. " 2>&1"
    )

    return success == true
        or (exitType == "exit" and exitCode == 0)
        or success == 0
end

function CanSelectToolChain(Inputs)
    if Inputs.SourceOs ~= "Windows" then
        return false
    end

    if Inputs.TargetLang == "C/CPP" then
        return IsCommandAvailable("cl")
    elseif Inputs.TargetLang == "LINK" then
        return IsCommandAvailable("link")
    end

    return false
end

function SelectToolChain(Inputs)
    return "msvc-cmd.lua"
end

return {
    CanSelectToolChain = CanSelectToolChain,
    SelectToolChain = SelectToolChain
}