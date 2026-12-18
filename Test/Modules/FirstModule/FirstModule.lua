FirstModuleRules = {
    PublicIncludes = { "Public" };
    PrivateIncludes = { "." };

    PublicDependencies = {"SecondModule", "TestPlugModule"};
    PrivateDependencies = {};

    CodeDirectories = { "Source" };
}