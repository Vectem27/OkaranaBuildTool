# Okarana Build Tool

Okarana Build Tool (OBT) is a cross-platform C, C++ and Assembly build system organized around Lua configuration files.

OBT is designed for projects with many modules and dependencies. Lua rules let a project execute environment checks, copy files, select values from the host platform, and add project-specific build rules.

## Building OBT

OBT requires CMake 3.20 or newer and a C++20 compiler.

### Windows

From the repository root:

```bat
m-compile.bat
```

Choose a build type (Debug by default), command display (disabled by default),
target architecture and environment (both native by default). Explicit Windows
targets support x86-64 and ARM64 with MSVC or GNU. MSVC requires Visual Studio
2019, 2022 or 2026 with the corresponding C++ tools. GNU requires Ninja and
the `x86_64-w64-mingw32-gcc`/`g++` or `aarch64-w64-mingw32-gcc`/`g++` pair
in `PATH`. Pass `-c` to remove the `Build` directory:

```bat
m-compile.bat -c
```

### Linux and macOS

From the repository root:

```bash
./x-compile.sh
```

The same script works on Linux and macOS. Choose a build type (Debug by default),
command display (disabled by default), target architecture and environment
(both native by default). Explicit Linux targets support x86-64 and ARM64
with GNU or musl. The matching GCC and G++ cross-compilers and their target
libraries must be installed and available in `PATH`: for example,
`aarch64-linux-musl-gcc` and `aarch64-linux-musl-g++` for ARM64/musl. On macOS,
explicit targets support x86-64 and ARM64 using the Apple toolchain.
Pass `-c` to remove the `Build` directory:

```bash
./x-compile.sh -c
```

CMake builds Lua from the bundled sources using the selected configuration.
Native builds place the executable and its resources in `Bin/<configuration>/`
(for example, `Bin/Debug/` or `Bin/Release/`). Explicit targets use
`Bin/<target>/<configuration>/`, such as `Bin/aarch64-linux-musl/Release/`.
Their CMake build trees are kept separately under `Build/targets/`.
When configuring a single-configuration generator directly with CMake, set
`CMAKE_BUILD_TYPE` to select the configuration directory.

### Unit tests

Configure with `BUILD_TESTING` enabled to build the tests in `Tests/`. CMake uses
an installed Catch2 3 package when available, otherwise it downloads Catch2.

```bash
cmake -S . -B Build -DBUILD_TESTING=ON
cmake --build Build --target OBTTests
ctest --test-dir Build --output-on-failure
```

## Running a build

The executable name is `OkaranaBuildTool` (without an extension on Linux and macOS).

```text
OkaranaBuildTool build [OPTIONS] <unit-root> <unit-name> <unit-type> <build-target>
```

The four positional arguments are:

- `unit-root`: project directory containing the unit rules, modules and targets.
- `unit-name`: unit name used to locate and execute the unit rules.
- `unit-type`: unit type declared in the Lua build configuration.
- `build-target`: target name declared in the target rules.

Example using the test project:

```bash
./Bin/Debug/OkaranaBuildTool build Test TestUnitRules Project TestTarget -c Test/BuildConfig.lua
```

`x-test.sh` contains the same command.

### Command options

| Option | Description |
| --- | --- |
| `-c`, `--config` | Existing Lua build configuration file. When omitted, OBT uses `Resources/Scripts/DefaultBuildConfig.lua`. |
| `--cpu` | Target CPU name passed to the build configuration. |
| `-a`, `--cpu-architecture` | Target CPU architecture, such as `X86_64` or `ARM64`. |
| `-e`, `--env` | Target compiler environment, such as `MSVC` or `GNU`. |
| `-s`, `--system` | Target operating system, such as `Linux` or `Windows`. |
| `-t`, `--toolchain` | Toolchain override. |
| `--build-tests` | Build the regular unit first, then build executable unit-test modules. |
| `--only-tests` | Build only executable unit-test modules. |

The target system, architecture and environment default to the host platform when their options are omitted. A Linux musl build selected by the script defaults to `MUSL`, and a MinGW build defaults to `GNU`. On macOS, the implementation currently reports the system as `Mac` and the environment as `Apple`.

These values are configuration names passed into toolchain selection and Lua rules; OBT does not maintain a strict enum of allowed values.

### Dependencies

External units can be added with a repeatable dependency option:

```text
OkaranaBuildTool build [OPTIONS] \
  --dependency <root-path> <unit-name> <unit-type> <target-name> \
  <unit-root> <unit-name> <unit-type> <build-target>
```

For example:

```bash
./bin/OkaranaBuildTool build \
  --dependency ../Engine Engine SharedLibrary Release \
  . Game Executable Release
```

The dependency root must be an existing directory.

## Project structure

OBT does not require a fixed directory layout. The Lua build configuration controls the locations and names of unit, module and target rules.

The default configuration uses this layout:

```text
<unit-root>/
├── Modules/
│   └── <module-name>/
│       └── <module-name>.Module.lua
├── Tests/
│   └── <test-module-name>/
├── Targets/
│   └── <target-name>.Target.lua
└── <unit-name>.lua
```

The test configuration in `Test/` demonstrates a custom layout:

```text
Test/
├── BuildConfig.lua
├── Test.Project.lua
├── Targets/
│   └── TestTarget.Target.lua
├── Modules/
│   ├── FirstModule/
│   │   └── FirstModule.lua
│   └── SecondModule/
│       └── SecondModule.lua
└── UnitTests/
    └── FirstTestModule/
        └── FirstTestModule.lua
```

## Build configuration

A build configuration is a Lua file that maps unit types to their source layout and build behavior.

```lua
Units = {
    Executable = {
        UnitRulesFileName = "{UnitName}.lua",
        UnitRulesFieldName = "{UnitName}Rules",

        BuildDirectory = "Build/{TargetName}",

        ModuleDirectories = {"Modules/{ModuleName}"},
        ModuleRulesFileName = "{ModuleName}.Module.lua",
        ModuleRulesFieldName = "{ModuleName}Rules",

        UnitTestModuleDirectories = {"Tests/{ModuleName}"},

        TargetsDirectory = "Targets",
        TargetRulesFileName = "{TargetName}.Target.lua",
        TargetRulesFieldName = "{TargetName}Rules",

        SubUnits = {},
        BuildType = "Executable"
    }
}
```

The supported build configuration fields are:

- `UnitRulesFileName`: unit rules filename template.
- `UnitRulesFieldName`: Lua table name containing the unit rules.
- `BuildDirectory`: output directory template.
- `ModuleDirectories`: directories searched for regular modules.
- `ModuleRulesFileName`: module rules filename template.
- `ModuleRulesFieldName`: Lua table name containing module rules.
- `UnitTestModuleDirectories`: directories searched for test modules.
- `TargetsDirectory`: directory containing target rules.
- `TargetRulesFileName`: target rules filename template.
- `TargetRulesFieldName`: Lua table name containing target rules.
- `SubUnits`: sub-unit types and their directories.
- `BuildType`: unit artifact type.

The build type parser recognizes:

- `Executable`
- `Static`
- `Shared`

For example:

```lua
BuildType = "Static"
```

> **Current inconsistency:** `Resources/Scripts/DefaultBuildConfig.lua` uses `BuildType = "SharedLibrary"` for the `SharedLibrary` unit type. The parser only recognizes `Shared`, so this value currently falls back to `Executable`. Custom build configurations should use `BuildType = "Shared"` until this is corrected.

Placeholders such as `{UnitName}`, `{ModuleName}` and `{TargetName}` are replaced by the build system.

### Sub-unit configuration

An entry in `SubUnits` has the following fields:

```lua
SubUnits = {
    Plugins = {
        SubUnitDirectory = "Plugins",
        UnitType = "Plugin",
        FieldName = "Plugins"
    }
}
```

- `SubUnitDirectory`: directory relative to the unit root where sub-units are searched.
- `UnitType`: unit type declared in `Units`.
- `FieldName`: field name in the unit rules table containing sub-unit entries.

Sub-unit entries use a boolean `Compile` field:

```lua
Plugins = {
    PlugTest = {Compile = true}
}
```

## Units

A unit is an independently buildable component: an executable, a shared or static library, a plugin or an engine.

A unit rules file declares its modules, test modules and sub-units.

```lua
GameRules = {
    Modules = {
        Game = {},
        Gameplay = {}
    },

    UnitTestModules = {
        GameplayTests = {ContainTests = true}
    }
}
```

- Entries in `Modules` are regular modules.
- Entries in `UnitTestModules` are test modules.
- `ContainTests = true` marks a test module as an executable test entry point.
- Sub-units are declared according to the `SubUnits` entries in the build configuration.

Unit rules execute in Lua, so a project may use environment values and helper functions to construct these tables dynamically.

### Unit rule fields

| Field | Lua type | Accepted or expected values |
| --- | --- | --- |
| `Modules` | table | Module names as keys. Usually use an empty table: `ModuleName = {}`. |
| `UnitTestModules` | table | Test-module names as keys. `ContainTests` is an optional boolean. |
| `ContainTests` | boolean | `true` to compile the module as a standalone test executable; `false` or omitted otherwise. |
| `Plugins` or another sub-unit field | table | Sub-unit names as keys. Each entry accepts `Compile = true` or `Compile = false`. |
| `Definitions` | table | Map of definition names to string, integer, float or boolean values. |
| `Undefinitions` | array | Array of macro names represented as strings. |

Sub-unit field names are not fixed: they are selected by `SubUnits.<name>.FieldName` in the build configuration.

### Unit definitions

A unit rules file or target rules file can define or undefine preprocessor values:

```lua
Definitions = {
    GAME_VERSION = "1",
    PLATFORM_WINDOWS = true
},

Undefinitions = {
    "LEGACY_API"
}
```

Unit definitions are private to the unit. Target definitions are also shared with sub-units.

## Modules

A module is a logical collection of source files and build rules. Modules are compiled and then linked according to the unit and dependency graph.

```lua
RenderingRules = {
    CodeDirectories = {"Source"},

    PublicIncludes = {"Public"},
    PrivateIncludes = {"Source/Private"},

    PublicDependencies = {"Core"},
    PrivateDependencies = {"PlatformAbstraction"},

    PublicDefinitions = {
        RENDER_API = '"export"'
    },
    PrivateDefinitions = {
        RENDER_BUILD = "1"
    },

    PublicUndefinitions = {},
    PrivateUndefinitions = {},

    FileToIgnore = {"**/generated/**", "**/test*.cpp"}
}
```

The supported module fields are:

- `CodeDirectories`: source directories relative to the module root.
- `PublicIncludes`: include directories exposed to dependent modules.
- `PrivateIncludes`: include directories used only by the module.
- `PublicDependencies`: dependencies whose public rules propagate to dependents.
- `PrivateDependencies`: dependencies used privately by the module.
- `PublicDefinitions` and `PublicUndefinitions`: public compile definitions.
- `PrivateDefinitions` and `PrivateUndefinitions`: private compile definitions.
- `Libraries`: additional libraries to link.
- `LibraryPaths`: directories containing additional libraries.
- `SharedLibraries`: shared libraries associated with the module.
- `FileToIgnore`: relative path patterns excluded from compilation.
- `ExportAll`: controls whole-library export behavior. If omitted, the default is false.

### Module rule value types

| Field | Lua type | Values |
| --- | --- | --- |
| `CodeDirectories` | array of strings | Paths relative to the module root. |
| `PublicIncludes`, `PrivateIncludes` | array of strings | Include paths relative to the module root. |
| `PublicDependencies`, `PrivateDependencies` | array of strings | Module names. |
| `Libraries` | array of strings | Library names or names without the platform-specific prefix and suffix as expected by the linker scripts. |
| `LibraryPaths` | array of strings | Library directory paths, currently relative to the project root. |
| `SharedLibraries` | array of strings | Shared-library names; support is experimental. |
| `PublicDefinitions`, `PrivateDefinitions` | table | Definition name keys with string, integer, float or boolean values. |
| `PublicUndefinitions`, `PrivateUndefinitions` | array of strings | Macro names to remove. |
| `FileToIgnore` | array of strings | Relative glob patterns. |
| `ExportAll` | boolean | `true` for whole-archive export, `false` otherwise. |

Definition booleans are converted to `"true"` or `"false"`. Lua floats and integers are converted to strings.

### Include visibility

Public include paths and public definitions are propagated through public dependencies. Private include paths and definitions apply only to the module's own source files.

If `A` publicly depends on `B`, and `B` publicly depends on `C`, then `A` receives `C` through the public dependency chain.

If `A` privately depends on `B`, `B`'s public dependencies are added to `A` as private dependencies.

### File exclusion

`FileToIgnore` accepts relative paths and glob patterns. Paths use `/` internally, even on Windows.

Supported wildcard behavior:

- `*` matches any sequence within one directory level.
- `**` matches across directory levels.
- `**/` may match zero or more directory levels.

Examples:

```lua
FileToIgnore = {
    "*temp.c",
    "Old/*.cpp",
    "Release/**/test*.cpp"
}
```

### Libraries

Additional library paths are currently relative to the project root. Additional libraries are associated with module dependencies and propagate according to the module visibility rules.

Shared libraries are copied to the unit build output directory. Their support is experimental and they are not automatically linked.

The `Copy` Lua helper can be used for explicit file or directory copying:

```lua
Copy("Assets", BuildOutputDirectory .. "/Assets", true)
```

## Targets

A target is a named set of compilation properties.

```lua
TestTargetRules = {
    CppStandard = "CPP20",
    CStandard = "C23",
    OptimisationLevel = "None",
    FloatingPointModel = "Precise",
    AddDebugInfo = true,

    Definitions = {
        PLATFORM_TEST = "1"
    },

    Undefinitions = {
        "LEGACY_API"
    },

    AdditionalInformation = {
        Subsystem = "CONSOLE"
    }
}
```

The target rules file is located through `TargetsDirectory`, `TargetRulesFileName` and `TargetRulesFieldName` in the build configuration.

Target properties are inherited by sub-units. Target definitions and undefinitions are shared with sub-units.

### Target field values

| Field | Lua type | Accepted values |
| --- | --- | --- |
| `CppStandard` | string | `CPP98`, `CPP03`, `CPP11`, `CPP14`, `CPP17`, `CPP20`, `CPP23`, `CPP26`. Unknown values default to `CPP17`. |
| `CStandard` | string | `C89`, `ANSI`, `C90`, `C95`, `C99`, `C11`, `C17`, `C23`. Unknown values default to `C17`. |
| `OptimisationLevel` | string | `MinSize`, `Aggressive`, `Standard`, `Fast`. Other values use no optimisation (`-O0`). |
| `FloatingPointModel` | string | `Fast` or `Strict`. Any other value does not enable a special floating-point mode. |
| `AddDebugInfo` | boolean | `true` to pass debug information to compilation and linking; `false` otherwise. |
| `Definitions` | table | Definition name keys with string, integer, float or boolean values. |
| `Undefinitions` | array | Macro names represented as strings. |
| `AdditionalInformation` | table | Arbitrary key/value properties. The Windows linker currently recognizes `Subsystem`; values include `CONSOLE` and `WINDOWS`. |

Any unrecognized target property is forwarded as additional compilation/linker information. Only `CppStandard`, `CStandard`, `OptimisationLevel`, `FloatingPointModel` and `AddDebugInfo` are handled specially by the current compiler.

### Target system, architecture and environment values

The command-line options and the target Lua fields accept these values:

**Systems**

| Lua value | Target triple OS |
| --- | --- |
| `Linux` | Linux |
| `Windows` | Windows |
| `macOS` | Darwin |
| `FreeBSD` | FreeBSD |
| `NetBSD` | NetBSD |
| `OpenBSD` | OpenBSD |
| `Android` | Linux-based Android target |
| `iOS` | iOS |
| `WASI` | WebAssembly System Interface |
| `None` | No operating-system suffix |

**CPU architectures**

| Lua value | Architecture |
| --- | --- |
| `X86` | i386 |
| `X86_64` | x86-64 |
| `ARM` | ARM |
| `ARM64` | ARM64/AArch64 |
| `RISC_V32` | RISC-V 32-bit |
| `RISC_V64` | RISC-V 64-bit |
| `WASM32` | WebAssembly 32-bit |
| `WASM64` | WebAssembly 64-bit |
| `LOONGARCH64` | LoongArch 64-bit |

**Environments**

| Lua value | Target environment |
| --- | --- |
| `GNU` | GNU |
| `MUSL` | musl |
| `MSVC` | MSVC |
| `GNU_EABI` | GNU EABI |
| `GNU_EABIHF` | GNU EABI hard-float |
| `EABI` | EABI |
| `Android` | Android |
| `MacABI` | macOS ABI |

Windows accepts `MSVC` or `GNU`. Linux accepts `GNU`, `MUSL`, `GNU_EABI` or `GNU_EABIHF`.

The `Cpu` value is free-form and is passed to the compiler as `-mcpu=<value>`. It has no fixed list.

## Lua helpers

Lua configuration scripts receive generated fields and may call the Lua standard libraries enabled by OBT.

Examples of project-specific fields include:

- `OBT_VERSION`, `OBT_MAJOR_VERSION`, `OBT_MINOR_VERSION`, `OBT_PATCH_VERSION`
- `UnitName`
- `System`
- `Architecture`
- `Environment`
- `Cpu`
- `UnitRoot`
- `ModuleRoot`
- `BuildOutputDirectory`

> **Current `Cpu` inconsistency:** `--cpu` is used by the unit and toolchain target, but the Lua `Cpu` injected field is currently set from the architecture value in `App.cpp`. Lua rules should not rely on `Cpu` until this mapping is corrected.

OBT also provides these helper functions:

- `DirectoryExists(path)`
- `CreateDirectories(path)`
- `ListFiles(directory)`
- `Copy(source, destination, updateExisting)`

`Copy` returns `true` when the source exists and the copy succeeds. The `updateExisting` argument is optional and defaults to `false`.
