
dofile(scriptPath .. "clang-common.lua")

function CreateLinkOptimisationOptions(bDebug, OptiLvl, Type)
    local Opt = bDebug and "-g " or ""
    Opt = Opt .. (Type == "Shared" and "-shared " or "")

    if OptiLvl == "MinSize" then
        Opt = Opt .. "-Wl,/OPT:REF "
    elseif OptiLvl == "Aggressive" then
        Opt = Opt .. "-O1 "
    elseif OptiLvl == "Fast" then
        Opt = Opt .. "-Wl,/OPT:REF "
    end

    return Opt
end

function CreateLinkCmd(Inputs)
    local Command = "clang++ -fuse-ld=lld "
        .. CreateTargetOption(Inputs.System, Inputs.Architecture, Inputs.Environment, Inputs.Cpu)
        .. CreateLinkOptimisationOptions(Inputs.Debug, Inputs.Optimisation, Inputs.LinkType)

    for _, value in ipairs(Inputs.Objects) do
        Command = Command .. '"' .. value .. '" '
    end

    for _, value in ipairs(Inputs.LibPaths) do
        Command = Command .. '-Wl,/LIBPATH:"' .. value .. '" '
    end

    for _, value in ipairs(Inputs.Libs) do
        for lib, libInfos in pairs(value) do
            if libInfos.ExportAll then
                Command = Command .. '-Wl,/WHOLEARCHIVE:"' .. lib .. '.lib" '
            else
                Command = Command .. '"' .. libInfos.Directory .. "/" .. lib .. '.lib" '
            end
        end
    end

    for _, value in ipairs(Inputs.SharedLibs) do
        Command = Command .. '"' .. value .. '.lib" '
    end

    if  type(Inputs.AdditionalInformation.Subsystem) == "string" and Inputs.AdditionalInformation.Subsystem ~= "" then
        Command = Command .. "-Wl,/SUBSYSTEM:" .. Inputs.AdditionalInformation.Subsystem .. " "
    else
        Command = Command .. "-Wl,/SUBSYSTEM:CONSOLE "
    end

    if Inputs.LinkType == "Shared" then
        return Command .. '-o "' .. Inputs.OutputDir .. '\\' .. Inputs.OutputName .. '.dll"'
    end

    return Command .. '-o "' .. Inputs.OutputDir .. '\\' .. Inputs.OutputName .. '.exe"'
end
