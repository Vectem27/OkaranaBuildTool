SecondModuleRules = {
    PublicIncludes = { "Public" };
    PrivateIncludes = { "." };

    PublicDependencies = {};
    PrivateDependencies = {};

    CodeDirectories = { "Source" };

    Definitions = {
        TEST_DEF = System == "Windows" and '"String on windows"' or '"String on linux"'
    }
}