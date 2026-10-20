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


function GetDefaultToolchain(Inputs)
    if Inputs.TargetOs == "Windows" then
        return "msvc"
    else
        return "clang"
    end

    return ""
end