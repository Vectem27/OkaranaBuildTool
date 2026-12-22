#!/bin/bash

cd -- "$(dirname -- "$0")" || exit 1

if [[ "$1" == "-c" ]]; then
    echo "Cleaning project..."
    rm -rf -- Build || exit 1
    exit 0
fi

case "$(uname -s)" in
    Linux) system=linux ;;
    Darwin) system=macos ;;
    *) echo "Unsupported host system." >&2; exit 1 ;;
esac

case "$(uname -m)" in
    x86_64|amd64) host_arch=x86_64 ;;
    arm64|aarch64) host_arch=arm64 ;;
    *) host_arch=unknown ;;
esac

while true; do
    echo "Compilation type : 1. Debug  2. Release  3. RelWithDebInfo  4. MinSizeRel"
    IFS= read -r -p "Default [1] : " build_choice || exit 1
    case "$build_choice" in
        ""|1) build_type=Debug; break ;;
        2) build_type=Release; break ;;
        3) build_type=RelWithDebInfo; break ;;
        4) build_type=MinSizeRel; break ;;
        *) echo "Invalid choice." ;;
    esac
done

while true; do
    IFS= read -r -p "Compile with OBT command display ? [y/N] : " display_choice || exit 1
    case "$display_choice" in
        [yY]) commands_print=ON; break ;;
        ""|[nN]) commands_print=OFF; break ;;
        *) echo "Invalid choice." ;;
    esac
done

while true; do
    echo "Target architecture: 1. Native  2. x86_64  3. ARM64"
    IFS= read -r -p "Default [1]: " arch_choice || exit 1
    case "$arch_choice" in
        ""|1) target_arch=$host_arch; arch_choice=1; break ;;
        2) target_arch=x86_64; break ;;
        3) target_arch=arm64; break ;;
        *) echo "Invalid choice." ;;
    esac
done

build_dir=Build
cmake_args=()
target_env=
if [[ "$system" == linux ]]; then
    while true; do
        echo "Target environment: 1. Native  2. GNU  3. musl"
        IFS= read -r -p "Default [1]: " env_choice || exit 1
        case "$env_choice" in
            ""|1)
                if [[ "$arch_choice" != 1 ]]; then
                    echo "Select GNU or musl for an explicitly selected architecture."
                    continue
                fi
                break ;;
            2) target_env=gnu; break ;;
            3) target_env=musl; break ;;
            *) echo "Invalid choice." ;;
        esac
    done
    if [[ -n "$target_env" ]]; then
        case "$target_arch" in
            x86_64) triple_arch=x86_64 ;;
            arm64) triple_arch=aarch64 ;;
            *) echo "Unsupported native architecture; select x86_64 or ARM64." >&2; exit 1 ;;
        esac
        triple="${triple_arch}-linux-${target_env}"
        cc="${triple}-gcc"
        cxx="${triple}-g++"
        if ! command -v "$cc" >/dev/null || ! command -v "$cxx" >/dev/null; then
            echo "Missing cross-compilers: $cc and $cxx must be available in PATH." >&2
            exit 1
        fi
        build_dir="Build/targets/$triple"
        cmake_args+=("-DCMAKE_SYSTEM_NAME=Linux" "-DCMAKE_SYSTEM_PROCESSOR=$triple_arch"
            "-DCMAKE_C_COMPILER=$cc" "-DCMAKE_CXX_COMPILER=$cxx"
            "-DOBT_OUTPUT_DIRECTORY=$PWD/Bin/$triple")
        if [[ "$target_env" == musl ]]; then
            cmake_args+=("-DOBT_LINUX_MUSL=ON")
        fi
    fi
else
    echo "Target environment: Apple"
    if [[ "$arch_choice" != 1 ]]; then
        build_dir="Build/targets/macos-$target_arch"
        cmake_args+=("-DCMAKE_OSX_ARCHITECTURES=$target_arch"
            "-DOBT_OUTPUT_DIRECTORY=$PWD/Bin/macos-$target_arch")
    fi
fi

echo "Compiling project: $build_type..."
cmake -S . -B "$build_dir" "-DCMAKE_BUILD_TYPE=$build_type" \
    "-DCMAKE_EXPORT_COMPILE_COMMANDS=ON" \
    "-DENABLE_COMMANDS_PRINT=$commands_print" "${cmake_args[@]}" || exit 1
cmake --build "$build_dir" --config "$build_type" || exit 1
