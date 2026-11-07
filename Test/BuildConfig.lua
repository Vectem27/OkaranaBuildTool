Units = {
    Project = {
        UnitRulesFileName = "{UnitName}.Project.lua";
        UnitRulesFieldName = "{UnitName}UnitRules";

        BuildDirectory = "Build/{TargetName}";

        ModuleDirectories = {"Modules/{ModuleName}"};
        ModuleRulesFileName = "{ModuleName}.lua";
        ModuleRulesFieldName = "{ModuleName}Rules";

        UnitTestModuleDirectories = { "UnitTests/{ModuleName}" };

        TargetsDirectory = "Targets";
        TargetRulesFileName = "{TargetName}.Target.lua";
        TargetRulesFieldName = "{TargetName}Rules";

        SubUnits = {
            StandardPlugins = {
                UnitType = "Plugin";
                SubUnitDirectory = "Plugins";
                FieldName = "Plugins"
            }
        },

        BuildType = "Executable"
    };

    Plugin = {
        UnitRulesFileName = "{UnitName}.Plugin.lua";
        UnitRulesFieldName = "{UnitName}UnitRules";

        BuildDirectory = "Build/{TargetName}";

        ModuleDirectories = {"Modules/{ModuleName}"};
        ModuleRulesFileName = "{ModuleName}.lua";
        ModuleRulesFieldName = "{ModuleName}Rules";

        BuildType = "Static"
    }
}