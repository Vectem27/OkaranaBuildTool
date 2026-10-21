local Architectures = {
    X86 = "i386",
    X86_64 = "x86_64",
    ARM = "arm",
    ARM64 = "aarch64"
}

local function Quote(Value)
    return '"' .. tostring(Value):gsub('"', '\\"') .. '"'
end


function CreateTargetOption(System, Architecture, Environment, Cpu)
    assert(type(System) == "string", "System must be a string")
    assert(type(Architecture) == "string", "Architecture must be a string")
    assert(Environment == nil or type(Environment) == "string", "Environment must be a string or nil")
    assert(Cpu == nil or type(Cpu) == "string", "Cpu must be a string or nil")
    assert(System == "Windows", "This toolchain only supports Windows")

    local RealArch = assert(Architectures[Architecture], "Unsupported architecture: " .. Architecture)
    local Env = Environment or "MSVC"

    assert(Env == "" or Env == "MSVC", "Unsupported Windows environment: " .. Env)

    local Triple = RealArch .. "-pc-windows-msvc"
    local Options = "-target " .. Triple .. " "

    if Cpu and Cpu ~= "" then
        Options = Options .. "-mcpu=" .. Cpu .. " "
    end

    return Options
end

function GetCompilationCmd(Lang, Standard)
    local CStandard = {
        ANSI = "c89",
        CPP = "c89",
        C90 = "c90",
        C95 = "c95",
        C99 = "c99",
        C11 = "c11",
        C17 = "c17",
        C23 = "c23"
    }

    local CPPStandard = {
        CPP98 = "c++98",
        CPP03 = "c++03",
        CPP11 = "c++11",
        CPP14 = "c++14",
        CPP17 = "c++17",
        CPP20 = "c++20",
        CPP23 = "c++23",
        CPP26 = "c++26"
    }

    if Lang == "C" then
        return "clang -std=" .. (CStandard[Standard] or "c17") .. " "
    elseif Lang == "OBJECTIVE_C" then
        return "clang -x objective-c -std=" .. (CStandard[Standard] or "c17") .. " "
    elseif Lang == "OBJECTIVE_CPP" then
        return "clang++ -x objective-c++ -std=" .. (CPPStandard[Standard] or "c++17") .. " "
    elseif Lang == "CPP" then
        return "clang++ -std=" .. (CPPStandard[Standard] or "c++17") .. " "
    elseif Lang == "ASM" then
        return "clang -x assembler-with-cpp "
    end

    return "clang "
end

function CreateCompilationOptimisationOptions(bDebug, OptiLvl, FloatModel, bShared)
    local Opt = bDebug and "-g " or ""

    if FloatModel == "Fast" then
        Opt = Opt .. "-ffast-math "
    elseif FloatModel == "Strict" then
        Opt = Opt .. "-fno-fast-math -ffp-contract=off "
    end

    if OptiLvl == "MinSize" then
        Opt = Opt .. "-Oz "
    elseif OptiLvl == "Aggressive" or OptiLvl == "Fast" then
        Opt = Opt .. "-O3 "
    elseif OptiLvl == "Standard" then
        Opt = Opt .. "-O2 "
    else
        Opt = Opt .. "-O0 "
    end

    return Opt
end

function CreateCompileCmd(Inputs)
    local Command = GetCompilationCmd(Inputs.Language, Inputs.Standard)
        .. CreateTargetOption(Inputs.System, Inputs.Architecture, Inputs.Environment, Inputs.Cpu)
        .. CreateCompilationOptimisationOptions(
            Inputs.Debug,
            Inputs.Optimisation,
            Inputs.FloatingPoint,
            Inputs.Shared
        )

    Command = Command .. "-MMD -MF " .. Quote(Inputs.OutFile .. ".dep") .. " "

    for Name, Value in pairs(Inputs.Definitions or {}) do
        local Definition = tostring(Value)

        if type(Value) == "string" then
            Definition = Quote(Value)
        end

        Command = Command .. "-D" .. Name .. "=" .. Definition .. " "
    end

    for _, Value in ipairs(Inputs.Undefinitions or {}) do
        Command = Command .. "-U" .. Value .. " "
    end

    for _, Value in ipairs(Inputs.IncludePaths or {}) do
        Command = Command .. "-I" .. Quote(Value) .. " "
    end

    Command = Command .. "-c " .. Quote(Inputs.InFile)
        .. " -o " .. Quote(Inputs.OutFile)

    return Command
end

function GetFileDependencies(FileName)
    local File = assert(io.open(FileName .. ".dep", "r"))
    local Content = File:read("*a")
    File:close()

    Content = Content:gsub("\\%s*\n", "")

    local Dependencies = {}
    local DependencyPart = Content:match(":%s*(.*)")

    if not DependencyPart then
        return Dependencies
    end

    for Dependency in DependencyPart:gmatch("%S+") do
        table.insert(Dependencies, Dependency)
    end

    return Dependencies
end

function CreateArchiveCmd(Inputs)
    local Command = "llvm-ar rcDs "
        .. Quote(Inputs.OutDir .. "/" .. Inputs.Library .. ".lib")
        .. " "

    for _, Value in ipairs(Inputs.Objects) do
        Command = Command .. Quote(Value) .. " "
    end

    return Command
end

function CreateLinkOptimisationOptions(bDebug, OptiLvl, Type)
    local Opt = bDebug and "-g " or ""

    if Type == "Shared" then
        Opt = Opt .. "-shared "
    end

    if OptiLvl == "MinSize" then
        Opt = Opt .. "-O2 "
    elseif OptiLvl == "Aggressive" or OptiLvl == "Fast" then
        Opt = Opt .. "-O3 "
    elseif OptiLvl == "Standard" then
        Opt = Opt .. "-O2 "
    end

    return Opt
end

function CreateLinkCmd(Inputs)
    local Command = "clang++ -fuse-ld=lld "
        .. CreateTargetOption(Inputs.System, Inputs.Architecture, Inputs.Environment, Inputs.Cpu)
        .. CreateLinkOptimisationOptions(
            Inputs.Debug,
            Inputs.Optimisation,
            Inputs.LinkType
        )

    for _, Value in ipairs(Inputs.Objects or {}) do
        Command = Command .. Quote(Value) .. " "
    end

    for _, Value in ipairs(Inputs.LibPaths or {}) do
        Command = Command .. "-L" .. Quote(Value) .. " "
    end

    for _, Group in ipairs(Inputs.Libs or {}) do
        for Lib, LibInfos in pairs(Group) do
            local Library = Lib .. ".lib"

            if LibInfos.ExportAll then
                Command = Command .. "-Wl,/WHOLEARCHIVE:" .. Quote(Library) .. " "
            else
                Command = Command .. Quote(Library) .. " "
            end
        end
    end

    for _, Value in ipairs(Inputs.SharedLibs or {}) do
        Command = Command .. Quote(Value .. ".lib") .. " "
    end

    if Inputs.LinkType == "Shared" then
        Command = Command .. "-o "
            .. Quote(Inputs.OutputDir .. "/" .. Inputs.OutputName .. ".dll")
    else
        Command = Command .. "-o "
            .. Quote(Inputs.OutputDir .. "/" .. Inputs.OutputName .. ".exe")
    end

    return Command
end