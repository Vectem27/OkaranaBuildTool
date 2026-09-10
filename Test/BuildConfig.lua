units = {
    Project = {
        UnitRulesFileName = "{UnitName}.{UnitType}.lua";
        UnitRulesFieldName = "{UnitName}Rules";

        BuildDirectory = "Build/{TargetName}";

        ModuleDirectory = "Modules/{ModuleName}";
        ModuleRulesFileName = "{ModuleName}.lua";
        ModuleRulesFieldName = "{ModuleName}Rules";

        TargetsDirectory = "Targets";
        TargetRulesFileName = "{TargetName}.Target.lua";
        TargetRulesFieldName = "{TargetName}Rules";

        SubUnits = {
            StandardPlugins = {
                UnitType = "Plugin";
                SubUnitDirectory = "Plugins";
                RecursiveDir = true;
            }
        }
    };

    Plugin = {
        UnitRulesFileName = "{UnitName}.{UnitType}.lua";
        UnitRulesFieldName = "{UnitName}Rules";

        BuildDirectory = "Build/{TargetName}";

        ModuleDirectory = "Modules/{ModuleName}";
        ModuleRulesFileName = "{ModuleName}.lua";
        ModuleRulesFieldName = "{ModuleName}Rules";
    }
}