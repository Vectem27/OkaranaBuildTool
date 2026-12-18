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

local function CommandAvailable(cmd)
    local isWindows = package.config:sub(1, 1) == "\\"

    if isWindows then
        command = cmd .. " >nul 2>&1"
    else
        command = cmd .. " >/dev/null 2>&1"
    end

    local success = os.execute(command)
    return success == true or success == 0
end

function CanSelectToolChain(Inputs)
    if Inputs.TargetLang == "C/CPP" or Inputs.TargetLang == "LINK" then
        return CommandAvailable("clang -v") and CommandAvailable("clang++ -v") and CommandAvailable("llvm-ar --version")
    end

    return false
end


function SelectToolChain(Inputs, ToolchainCmdType)
    if ToolchainCmdType == "Compile" then
        return "Compiling/clang.lua"
    elseif ToolchainCmdType == "Archive" then
        return "Archiving/llvm.lua"
    elseif ToolchainCmdType ~= "Link" then
        return ""
    end

    if Inputs.SourceOs == "Windows" then
        return "Linking/windows-clang.lua"
    else
        return "Linking/linux-clang.lua"
    end
end

return {
    CanSelectToolChain = CanSelectToolChain,
    SelectToolChain = SelectToolChain
}