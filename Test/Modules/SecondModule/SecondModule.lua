SecondModuleRules = {
    PublicIncludes = { "Public" };
    PrivateIncludes = { "." };

    PublicDependencies = {};
    PrivateDependencies = {};

    CodeDirectories = { "Source" };

    PrivateDefinitions = {
        TEST_DEF = System == "Windows" and '"String on windows"' or '"String on linux"'
    };
    PublicDefinitions = {
        TEST_PUBLIC_DEF = '"Public definition"'
    };
}