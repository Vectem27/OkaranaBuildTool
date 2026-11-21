Units = {
    Executable = {
        UnitRulesFileName = "{UnitName}.lua";
        UnitRulesFieldName = "{UnitName}Rules";

        BuildDirectory = "Build/{TargetName}";

        ModuleDirectories = {"Modules/{ModuleName}"};
        ModuleRulesFileName = "{ModuleName}.Module.lua";
        ModuleRulesFieldName = "{ModuleName}Rules";

        UnitTestModuleDirectories = {"Tests/{ModuleName}"};

        TargetsDirectory = "Targets";
        TargetRulesFileName = "{TargetName}.Target.lua";
        TargetRulesFieldName = "{TargetName}Rules";

        SubUnits = {},

        BuildType = "Executable"
    };
    SharedLibrary = {
        UnitRulesFileName = "{UnitName}.lua";
        UnitRulesFieldName = "{UnitName}Rules";

        BuildDirectory = "Build/{TargetName}";

        ModuleDirectories = {"Modules/{ModuleName}"};
        ModuleRulesFileName = "{ModuleName}.Module.lua";
        ModuleRulesFieldName = "{ModuleName}Rules";

        UnitTestModuleDirectories = {"Tests/{ModuleName}"};
        
        TargetsDirectory = "Targets";
        TargetRulesFileName = "{TargetName}.Target.lua";
        TargetRulesFieldName = "{TargetName}Rules";

        SubUnits = {},

        BuildType = "SharedLibrary"
    };
}

function GetWindowsSdkLibPaths()
    local Paths = {}

    local Pipe = io.popen(
        'reg query "HKLM\\SOFTWARE\\Microsoft\\Windows Kits\\Installed Roots" /v KitsRoot10 2>nul'
    )

    if not Pipe then
        return Paths
    end

    local Output = Pipe:read("*a")
    Pipe:close()

    local Root = Output:match("KitsRoot10%s+REG_SZ%s+(.+)")
    if not Root then
        Root = Output:match("KitsRoot10%s+REG_EXPAND_SZ%s+(.+)")
    end

    if not Root then
        return Paths
    end

    Root = Root:gsub("%s+$", "")
    local LibRoot = Root .. "Lib\\"

    local Handle = io.popen('dir "' .. LibRoot .. '" /b /ad 2>nul')
    if not Handle then
        return Paths
    end

    local Versions = {}

    for Version in Handle:lines() do
        if Version:match("^%d+%.%d+%.%d+%.%d+$") then
            Versions[#Versions + 1] = Version
        end
    end

    Handle:close()

    table.sort(Versions, function(A, B)
        local function Parts(Value)
            local Result = {}
            for Part in Value:gmatch("%d+") do
                Result[#Result + 1] = tonumber(Part)
            end
            return Result
        end

        local AParts, BParts = Parts(A), Parts(B)

        for I = 1, math.max(#AParts, #BParts) do
            local AV = AParts[I] or 0
            local BV = BParts[I] or 0

            if AV ~= BV then
                return AV > BV
            end
        end

        return false
    end)

    for _, Version in ipairs(Versions) do
        local VersionRoot = LibRoot .. Version .. "\\"

        local UmPath = VersionRoot .. "um\\x64"
        local UcrtPath = VersionRoot .. "ucrt\\x64"

        local Check = io.popen(
            'if exist "' .. UmPath .. '\\user32.lib" (echo yes)'
        )

        local Exists = Check and Check:read("*a"):match("yes")
        if Check then
            Check:close()
        end

        if Exists then
            Paths[#Paths + 1] = UmPath

            local UcrtCheck = io.popen(
                'if exist "' .. UcrtPath .. '\\ucrt.lib" (echo yes)'
            )

            local UcrtExists = UcrtCheck and UcrtCheck:read("*a"):match("yes")
            if UcrtCheck then
                UcrtCheck:close()
            end

            if UcrtExists then
                Paths[#Paths + 1] = UcrtPath
            end

            return Paths
        end
    end

    return Paths
end

function GetCurrentDirectory()
    local source = debug.getinfo(1, "S").source

    if source:sub(1, 1) == "@" then
        local filepath = source:sub(2)
        local directory = filepath:match("(.*/)")
        if directory then
            return directory
        end
    end
    return nil
end
