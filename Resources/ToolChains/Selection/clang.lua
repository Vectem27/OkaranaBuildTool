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

function CanSelectToolChain(Inputs)

    if Inputs.TargetLang == "C/CPP" then
        local result = os.execute("clang --version > /dev/null 2>&1")
        local result_pp = os.execute("clang++ --version > /dev/null 2>&1")

        return (result == true or result == 0) and (result_pp == true or result_pp == 0)

    elseif Inputs.TargetLang == "LINK" then
        local result = os.execute("clang --version > /dev/null 2>&1")

        return (result == true or result == 0)
    end

    return false;
end


function SelectToolChain(Inputs)
    if Inputs.TargetOs == "Linux" or (Inputs.TargetOs == "" and Inputs.SourceOs == "Linux") then
        return "linux-clang.lua"
    end

    return ""
end