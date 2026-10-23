
local Architectures = {
    X86 = "i386",
    X86_64 = "x86_64",
    ARM = "arm",
    ARM64 = "aarch64",
    RISC_V32 = "riscv32",
    RISC_V64 = "riscv64",
    WASM32 = "wasm32",
    WASM64 = "wasm64",
    LOONGARCH64 = "loongarch64"
}

local Systems = {
    Linux = "linux",
    Windows = "windows",
    macOS = "darwin",
    FreeBSD = "freebsd",
    NetBSD = "netbsd",
    OpenBSD = "openbsd",
    Android = "linux",
    iOS = "ios",
    WASI = "wasi",
    None = "none"
}

local Environments = {
    GNU = "gnu",
    MUSL = "musl",
    MSVC = "msvc",
    GNU_EABI = "gnueabi",
    GNU_EABIHF = "gnueabihf",
    EABI = "eabi",
    Android = "android",
    MacABI = "macabi"
}

function CreateTargetOption(System, Architecture, Environment, Cpu)
    assert(type(System) == "string", "System must be a string")
    assert(type(Architecture) == "string", "Architecture must be a string")
    assert(type(Environment) == "string", "Environment must be a string")
    assert(Cpu == nil or type(Cpu) == "string", "Cpu must be a string or nil")

    local realArch = Architectures[Architecture]
    assert(realArch, "Unsupported architecture: " .. Architecture)

    local realOS = Systems[System]
    assert(realOS, "Unsupported target system: " .. System)

    local env = Environment ~= "" and Environments[Environment] or nil

    if Environment ~= "" then
        assert(env, "Unsupported target environment: " .. Environment)
    end

    if System == "Windows" then
        if env == nil then
            env = "msvc"
        end

        assert(
            env == "msvc" or env == "gnu",
            "Windows supports MSVC or GNU environments"
        )
    elseif System == "Linux" then
        if env == nil then
            env = "gnu"
        end

        assert(
            env == "gnu" or env == "musl"
                or env == "gnueabi" or env == "gnueabihf",
            "Unsupported Linux environment: " .. tostring(Environment)
        )
    end

    local vendor = "unknown"

    if System == "macOS" or System == "iOS" then
        vendor = "apple"
    elseif System == "Windows" then
        vendor = "pc"
    end

    local triple = realArch .. "-" .. vendor .. "-" .. realOS

    if env then
        triple = triple .. "-" .. env
    end

    local options = "-target " .. triple

    if Cpu and Cpu ~= "" then
        options = options .. " -mcpu=" .. Cpu
    end

    return options .. " "
end


function GetCompilationCmd(Lang, Standard)
    local function GetStandard_C(Standard)
        if Standard == "CPP" or Standard == "ANSI" then
            return 89
        elseif Standard == "C90" then
            return 90
        elseif Standard == "C95" then
            return 95
        elseif Standard == "C99" then
            return 99
        elseif Standard == "C11" then
            return 11
        elseif Standard == "C17" then
            return 17
        elseif Standard == "C23" then
            return 23
        end

        return 17
    end

    local function GetStandard_CPP(Standard)
        if Standard == "CPP98"  then
            return 98
        elseif Standard == "CPP03" then
            return 03
        elseif Standard == "CPP11" then
            return 11
        elseif Standard == "CPP14" then
            return 14
        elseif Standard == "CPP17" then
            return 17
        elseif Standard == "CPP20" then
            return 20
        elseif Standard == "CPP23" then
            return 23
        elseif Standard == "CPP26" then
            return 26
        end

        return 17
    end

    if Lang == "C" then
        return "clang -std=c" .. GetStandard_C(Standard) .. " "
    elseif Lang == "OBJECTIVE_C" then
        return "clang -x objective-c -std=c" .. GetStandard_C(Standard) .. " "
    elseif Lang == "OBJECTIVE_CPP" then
        return "clang -x objective-c++ -std=c" .. GetStandard_CPP(Standard) .. " "
    elseif Lang == "CPP" then
        return "clang++ -std=c++" .. GetStandard_CPP(Standard) .. " "
    elseif Lang == "ASM" then
        return "clang -x assembler-with-cpp  "
    end

    return "clang "
end