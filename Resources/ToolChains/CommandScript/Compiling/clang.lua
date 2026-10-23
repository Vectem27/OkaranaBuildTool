dofile(scriptPath .. "clang-common.lua")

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
        
        Command = Command .. '-D' .. index .. '=' .. Quote(value) .. ' '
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