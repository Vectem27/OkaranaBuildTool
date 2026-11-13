dofile(scriptPath .. "clang-common.lua")

function CreateLinkOptimisationOptions(bDebug, OptiLvl, Type)
    local Opt = bDebug and "-g " or ""
    Opt = Opt .. (Type == "Shared" and "-shared " or "")

    if OptiLvl == "MinSize" then
        Opt = Opt .. "-s -Wl,--gc-sections "
    elseif OptiLvl == "Aggressive" then
        Opt = Opt .. "-O1 "
    elseif OptiLvl == "Fast" then
        Opt = Opt .. "-Wl,--gc-sections "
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