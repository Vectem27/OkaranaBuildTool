function CreateArchiveCmd(Inputs)
    local Command = ""

    if (Inputs.System == "Windows") then
        Command = "llvm-ar rcDs "
            .. Quote(Inputs.OutDir .. "/" .. Inputs.Library .. ".lib")
            .. " "
    else
        Command = "llvm-ar rcDs "
            .. Quote(Inputs.OutDir .. "/lib" .. Inputs.Library .. ".a")
            .. " "
    end

    for _, Value in ipairs(Inputs.Objects) do
        Command = Command .. Quote(Value) .. " "
    end

    return Command
end