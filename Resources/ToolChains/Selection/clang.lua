--[[ 
    InputExample = {
        SourceOs = "Linux";
        SourceArchitecture = "X86_64";

        TargetOs = "Linux";
        TargetArchitecture = "X86_64";
        TargetEnv = "GNU";
        TargetCpu = "";

        TargetLang = "C"; --("LINK" for the link toolchain)
    }
]]

local function IsCommandAvailable(Command)
    local nullDevice = package.config:sub(1, 1) == "\\" and "NUL" or "/dev/null"
    local result = os.execute(Command .. " > " .. nullDevice .. " 2>&1")

    return result == true or result == 0
end

function CanSelectToolChain(Inputs)
    if Inputs.TargetLang == "C/CPP" then
        return IsCommandAvailable("clang --version")
            and IsCommandAvailable("clang++ --version")
    elseif Inputs.TargetLang == "LINK" then
        return IsCommandAvailable("clang --version")
    end

    return false
end


function SelectToolChain(Inputs)
    if Inputs.SourceOs == "Linux" then
        return "linux-clang.lua"
    elseif Inputs.SourceOs == "Windows" then
        return "windows-clang.lua"
    end
end

return {
    CanSelectToolChain = CanSelectToolChain,
    SelectToolChain = SelectToolChain
}