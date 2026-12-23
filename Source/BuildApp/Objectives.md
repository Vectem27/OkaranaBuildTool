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

## Comment gérer le multilanguages

Pour les units, on a des types de build/integration :
- Native: (objects: c, c++, asm, rustc)

enum class InteroperabilityType
{
    NativeABI,
    ForeignFunctionInterface,
    RuntimeBridge,
    DirectLanguageInterop,
    InterProcessCommunication
};

struct InteroperabilityInfo
{
    Language ProducerLanguage;
    Language ConsumerLanguage;

    InteroperabilityType Type;

    std::string ABI;
    std::vector<Artifact> Artifacts;
};


Cette structure est indicative : il faudra probablement compléter les informations selon le mécanisme utilisé.

Par exemple :
Producer	Consumer	Type	Artefact d'interface
C++	Rust	FFI	Header C
Rust	C++	FFI	Header C
C++	Java	RuntimeBridge	JNI bindings
C++	C#	RuntimeBridge	API native
C++	Swift	DirectLanguageInterop	Module map / headers
Go	C++	NativeABI	API C
Il faut aussi pouvoir représenter les opérations nécessaires pour construire cette interface.

Par exemple, une intégration JNI pourrait demander :
1. Compilation Java
2. Génération ou vérification des déclarations JNI
3. Compilation C++
4. Liaison de la bibliothèque native
5. Packaging de la bibliothèque et des classes


Une intégration Rust/C++ pourrait demander :
1. Génération du header C
2. Compilation Rust en cdylib
3. Compilation C++ avec le header
4. Liaison native
5. Préparation des dépendances d'exécution


## Function


```mermaid
flowchart TD
    A["Build Engine"] --> B["Build Graph"]

    B --> C["Compilation Operations"]
    B --> D["Integration Operations"]
    B --> E["Finalization Operations"]

    C --> F["C/C++ Compiler"]
    C --> G["Assembler"]
    C --> H["Rust Compiler"]
    C --> I["Java Compiler"]

    F --> J["Artifacts"]
    G --> J
    H --> J
    I --> J

    J --> D
    D --> K["Native Link / Runtime Integration"]

    K --> E
    E --> L["Executable / Library / Package"]
```

```mermaid
flowchart TD
    A["Build Engine"] --> B["Build Graph"]

    B --> C["Operation Planner"]
    C --> D["Language Compilers"]
    C --> E["Integration Handlers"]
    C --> F["Artifact Handlers"]

    D --> G["Compilation Operations"]
    E --> H["Integration Operations"]
    F --> I["Packaging / Deployment Operations"]

    G --> J["Artifact Registry"]
    H --> J
    I --> J

    J --> C

    B --> K["Scheduler"]
    K --> L["Execution"]
```