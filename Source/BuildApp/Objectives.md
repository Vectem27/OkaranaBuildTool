# Objectifs de l'upgrade:

Rendre independants les languages, de la compilation.

## Target config
- Target OS (Windows, Linux, MacOS, ...)
- Arch (x86_64, ARM, ...)
- ABI (GNU, MUSL, Apple)
- Options (Debug, optimisation, ...)
- Language (C, C++, ASM, Rust, ...)
- Toolchain pref/req (clang, gcc, msvc, custom, ...)

Ex :
Target:
    OS: Linux
    Architecture: X86_64
    ABI: GNU

Toolchains:
    C:
        Compiler: clang
    CXX:
        Compiler: clang++
    Rust:
        Compiler: rustc
    Assembly:
        Compiler: clang

## Artifacts

La compilation produit un artefacte du style :

struct CompiledArtifact
{
    Language SourceLanguage;
    FilePath ObjectFile;

    std::vector<std::string> RequiredLibraries;
    std::vector<std::string> RequiredLinkerOptions;
    std::vector<std::string> RequiredRuntimeLibraries;
};

Et le link plan rassemble :

struct LinkPlan
{
    std::vector<FilePath> ObjectFiles;
    std::vector<FilePath> StaticLibraries;
    std::vector<FilePath> SharedLibraries;

    std::vector<std::string> Libraries;
    std::vector<std::string> LinkerOptions;
    std::vector<std::string> RuntimeLibraries;
};


## Déroulement :

Lecture des paramettre d'entrées

Découverte du projet

Planification des étapes du build. + ordonancement des modules et des dependances

Copie du code dans build en le reorganisant (uniquement ce qui est necessaire et pas a jour)

Compilation

Archivage/link