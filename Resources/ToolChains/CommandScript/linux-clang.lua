--[[
    Compilation command


    ExampleInputs = {
        InFile = "File.cpp",
        OutFile = "File.o",
        Language = "CPP",
        Standard = 20,
        IncludePaths = {
            "../dsds.h"
        },
        Definitions = {
            TEST = 1,
            TEST2 = 2
        },
        Optimisation = "Fast", --None, Standard, Aggressive, Fast, MinSize
        Debug = true,
        Architecture = "X86_64",
        FloatingPoint = "Precise" --Precise(Optimized but safe), strict(Strict IEEE-754 compliance), fast
    }

]]

local Architectures = {
    X86 = "i386",
    X86_64 = "x86_64",
    ARM = "arm",
    ARM64 = "aarch64",
    RISC_V32 = "riscv32",
    RISC_V64 = "riscv64",
    WASM32 = "wasm32",
    WASM64 = "wasm64",
    LOONGARCH64 = "loongarch64"
}

local Systems = {
    Linux = "linux",
    Windows = "windows",
    macOS = "darwin",
    FreeBSD = "freebsd",
    NetBSD = "netbsd",
    OpenBSD = "openbsd",
    Android = "linux",
    iOS = "ios",
    WASI = "wasi",
    None = "none"
}

local Environments = {
    GNU = "gnu",
    MUSL = "musl",
    MSVC = "msvc",
    GNU_EABI = "gnueabi",
    GNU_EABIHF = "gnueabihf",
    EABI = "eabi",
    Android = "android",
    MacABI = "macabi"
}

function CreateTargetOption(System, Architecture, Environment, Cpu)
    assert(type(System) == "string", "System must be a string")
    assert(type(Architecture) == "string", "Architecture must be a string")
    assert(type(Environment) == "string", "Environment must be a string")
    assert(Cpu == nil or type(Cpu) == "string", "Cpu must be a string or nil")

    local realArch = Architectures[Architecture]
    assert(realArch, "Unsupported architecture: " .. Architecture)

    local realOS = Systems[System]
    assert(realOS, "Unsupported target system: " .. System)

    local env = Environment ~= "" and Environments[Environment] or nil

    if Environment ~= "" then
        assert(env, "Unsupported target environment: " .. Environment)
    end

    if System == "Windows" then
        if env == nil then
            env = "msvc"
        end

        assert(
            env == "msvc" or env == "gnu",
            "Windows supports MSVC or GNU environments"
        )
    elseif System == "Linux" then
        if env == nil then
            env = "gnu"
        end

        assert(
            env == "gnu" or env == "musl"
                or env == "gnueabi" or env == "gnueabihf",
            "Unsupported Linux environment: " .. tostring(Environment)
        )
    end

    local vendor = "unknown"

    if System == "macOS" or System == "iOS" then
        vendor = "apple"
    elseif System == "Windows" then
        vendor = "pc"
    end

    local triple = realArch .. "-" .. vendor .. "-" .. realOS

    if env then
        triple = triple .. "-" .. env
    end

    local options = "-target " .. triple

    if Cpu and Cpu ~= "" then
        options = options .. " -mcpu=" .. Cpu
    end

    return options
end

function GetCompilationCmd(Lang, Standard)
    local function GetStandard_C(Standard)
        if Standard == "CPP" or Standard == "ANSI" then
            return 89
        elseif Standard == "C90" then
            return 90
        elseif Standard == "C95" then
            return 95
        elseif Standard == "C99" then
            return 99
        elseif Standard == "C11" then
            return 11
        elseif Standard == "C17" then
            return 17
        elseif Standard == "C23" then
            return 23
        end

        return 17
    end

    local function GetStandard_CPP(Standard)
        if Standard == "CPP98"  then
            return 98
        elseif Standard == "CPP03" then
            return 03
        elseif Standard == "CPP11" then
            return 11
        elseif Standard == "CPP14" then
            return 14
        elseif Standard == "CPP17" then
            return 17
        elseif Standard == "CPP20" then
            return 20
        elseif Standard == "CPP23" then
            return 23
        elseif Standard == "CPP26" then
            return 26
        end

        return 17
    end

    if Lang == "C" then
        return "clang -std=c" .. GetStandard_C(Standard) .. " "
    elseif Lang == "OBJECTIVE_C" then
        return "clang -x objective-c -std=c" .. GetStandard_C(Standard) .. " "
    elseif Lang == "OBJECTIVE_CPP" then
        return "clang -x objective-c++ -std=c" .. GetStandard_CPP(Standard) .. " "
    elseif Lang == "CPP" then
        return "clang++ -std=c++" .. GetStandard_CPP(Standard) .. " "
    elseif Lang == "ASM" then
        return "clang -x assembler-with-cpp  "
    end

    return "clang "
end

function CreateCompilationOptimisationOptions(bDebug, OptiLvl, FloatModel, bShared)
    local Opt = bDebug and "-g " or ""

    Opt = Opt .. (bShared and "-fPIC " or "")

    if FloatModel == "Fast" then
        Opt = Opt .. "-ffast-math "   
    elseif FloatModel == "Strict" then
        Opt = Opt .. "-fno-fast-math -ffp-contract=off "
    end

    if OptiLvl == "MinSize" then
        Opt = Opt .. "-Os -ffunction-sections -fdata-sections "
    elseif OptiLvl == "Aggressive" then
        Opt = Opt .. "-O3 -flto -funroll-loops -fomit-frame-pointer "
    elseif OptiLvl == "Standard" then
        Opt = Opt .. "-O2 "
    elseif OptiLvl == "Fast" then
        Opt = Opt .. "-O3 -flto -funroll-loops -fomit-frame-pointer "
    else 
        Opt = Opt .. "-O0 "
    end

    return Opt
end

function CreateCompileCmd(Inputs)
    local Command = GetCompilationCmd(Inputs.Language, Inputs.Standard) 
        .. CreateTargetOption(Inputs.System, Inputs.Architecture, Inputs.Environment, Inputs.Cpu) 
        .. CreateCompilationOptimisationOptions(Inputs.Debug, Inputs.Optimisation, Inputs.FloatingPoint, Inputs.Shared)

    Command = Command .. (Inputs.Shared and "-fPIC " or "")
    Command = Command .. "-MMD -MF " .. Inputs.OutFile .. ".dep "

    for index, value in pairs(Inputs.Definitions) do
        Command = Command .. '-D"' .. index .. '"=\'' .. value .. '\' '
    end

    for _, value in ipairs(Inputs.Undefinitions) do
        Command = Command .. '-U"' .. value .. '" '
    end

    for _, value in ipairs(Inputs.IncludePaths) do
        Command = Command .. '-I"'  .. value .. '" '
    end

    Command = Command .. "-c " .. Inputs.InFile .. " -o " .. Inputs.OutFile
    return Command
end

function GetFileDependencies(FileName)
    local file = assert(io.open(FileName .. ".dep", "r"))
    local content = file:read("*a")
    file:close()
    content = content:gsub("\\%s*\n", "")

    local deps = {}
    local dep_part = content:match(":%s*(.*)")

    if not dep_part then
        return deps;
    end

    for dep in dep_part:gmatch("%S+") do
        table.insert(deps, dep)
    end

    return deps
end

--[[
    Archiver command
]]

function CreateArchiveCmd(Inputs)
    local Command = "ar rcDs " .. Inputs.OutDir .. "/lib" .. Inputs.Library .. ".a "
    
    for _, value in ipairs(Inputs.Objects) do
        Command = Command .. '"' .. value .. '" '
    end

    return Command
end

--[[
    Linker command
]]

function CreateLinkOptimisationOptions(bDebug, OptiLvl, Type)
    local Opt = bDebug and "-g " or ""
    Opt = Opt .. (Type == "Shared" and "-shared " or "")

    if OptiLvl == "MinSize" then
        Opt = Opt .. "-s -O2 -Wl,--gc-sections "
    elseif OptiLvl == "Aggressive" then
        Opt = Opt .. "-O3 -flto -Wl,-O1 "
    elseif OptiLvl == "Standard" then
        Opt = Opt .. "-O2 "
    elseif OptiLvl == "Fast" then
        Opt = Opt .. "-O3 -flto -Wl,--gc-sections "
    end

    return Opt
end

function CreateLinkCmd(Inputs)
    --Change rpath to change shared lib path
    local Command = "clang++ -fuse-ld=lld "
            .. CreateTargetOption(Inputs.System, Inputs.Architecture, Inputs.Environment, Inputs.Cpu)  
            .. CreateLinkOptimisationOptions(Inputs.Debug, Inputs.Optimisation, Inputs.LinkType)

    Command = Command .. "-Wl,-rpath,'$ORIGIN' "


    for _, value in ipairs(Inputs.RunPaths) do
        Command = Command .. "-Wl,-rpath,'$ORIGIN'/" .. value .. " "
    end
    for _, value in ipairs(Inputs.Objects) do
        Command = Command .. '"' .. value .. '" '
    end

    for _, value in ipairs(Inputs.LibPaths) do
        Command = Command .. '-L"' .. value .. '" '
    end

    for _, value in ipairs(Inputs.Libs) do
        if #value > 1 then
            Command = Command .. "-Wl,--start-group "
        end
        for lib, libInfos in pairs(value) do
            if libInfos.ExportAll then
                Command = Command .. "-Wl,--whole-archive "
            end
            Command = Command .. '-l' .. lib .. ' '
            if libInfos.ExportAll then
                Command = Command .. "-Wl,--no-whole-archive "
            end
        end
        if #value > 1 then
            Command = Command .. "-Wl,--end-group "
        end
    end

    for _, value in ipairs(Inputs.SharedLibs) do
        Command = Command .. '-l' .. value .. ' '
    end

    if (Inputs.LinkType == "Shared") then
        return Command .. "-o " .. Inputs.OutputDir .. "/" .. "lib" .. Inputs.OutputName .. ".so"
    end
    return Command .. "-o " .. Inputs.OutputDir .. "/" .. Inputs.OutputName
end




