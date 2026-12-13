cmake_minimum_required(VERSION 3.16)

project(rpi-os VERSION 0.1.0 LANGUAGES C ASM)

set(CMAKE_EXPORT_COMPILE_COMMANDS True)

# if we are already on aarch64 Linux platform, there's no need to cross-compile.
if(DEFINED AARCH64_PREFIX)
    set(aarch64_prefix "${AARCH64_PREFIX}")
    set(aarch64_gdb "gdb-multiarch")
    set(musl_flags "--target=aarch64")
elseif(CMAKE_SYSTEM_NAME STREQUAL "Linux" AND CMAKE_SYSTEM_PROCESSOR MATCHES "aarch64")
    set(aarch64_prefix "")
    set(aarch64_gdb "gdb")
    set(musl_flags "")
else()
    find_program(_gcc_none_linux "aarch64-none-linux-gnu-gcc")
    find_program(_gcc_linux "aarch64-linux-gnu-gcc")
    find_program(_gcc_elf "aarch64-elf-gcc")
    if(_gcc_none_linux)
        set(aarch64_prefix "aarch64-none-linux-gnu-")
    elseif(_gcc_linux)
        set(aarch64_prefix "aarch64-linux-gnu-")
    elseif(_gcc_elf)
        set(aarch64_prefix "aarch64-elf-")
    else()
        set(aarch64_prefix "aarch64-none-linux-gnu-")
    endif()
    set(aarch64_gdb "gdb-multiarch")
    set(musl_flags "--target=aarch64")
endif()

set(aarch64_gcc "${aarch64_prefix}gcc")
set(aarch64_ld "${aarch64_prefix}ld")
set(aarch64_objdump "${aarch64_prefix}objdump")
set(aarch64_objcopy "${aarch64_prefix}objcopy")

set(aarch64_qemu "qemu-system-aarch64")

add_subdirectory(src)
add_subdirectory(boot)

get_property(kernel_elf GLOBAL PROPERTY kernel_elf_path)
get_property(kernel_image GLOBAL PROPERTY kernel_image_path)
get_property(sd_image GLOBAL PROPERTY sd_image_path)

execute_process(
    COMMAND sh -c "${aarch64_qemu} --version | head -1 | cut -f 4 -d ' '"
    OUTPUT_VARIABLE qemu_version
    OUTPUT_STRIP_TRAILING_WHITESPACE)

if (qemu_version VERSION_LESS "6.2.0")
    set(qemu_machine "raspi3")
else()
    set(qemu_machine "raspi3b")
endif()
message("QEMU version: " ${qemu_version} ". Use " ${qemu_machine} ".")

set(qemu_flags
    -machine ${qemu_machine}
    -nographic
    -serial "null"
    -serial "mon:stdio"
    -drive "file=${sd_image},if=sd,format=raw"
    -kernel "${kernel_image}")

add_custom_target(qemu
    COMMAND ${aarch64_qemu} ${qemu_flags} -gdb tcp::1234
    DEPENDS sd-image)
add_custom_target(qemu-debug
    COMMAND ${aarch64_qemu} ${qemu_flags} -gdb tcp::1234 -S
    DEPENDS sd-image)
add_custom_target(debug
    COMMAND ${aarch64_gdb} --nx --quiet
            -ex "set architecture aarch64"
            -ex "file ${kernel_elf}"
            -ex "target remote localhost:1234"
    DEPENDS kernel)

set(musl_build_dir ${CMAKE_BINARY_DIR}/libc)
set(musl_install_dir ${CMAKE_BINARY_DIR}/libc-install)
set(musl_config ${musl_build_dir}/config.mak)
add_custom_command(
    COMMENT "Generating musl configuration..."
    OUTPUT ${musl_config}
    COMMAND ${CMAKE_COMMAND} -E make_directory ${musl_build_dir}
    COMMAND cd ${musl_build_dir} &&
            CROSS_COMPILE=${aarch64_prefix} ${CMAKE_CURRENT_SOURCE_DIR}/libc/configure
            --srcdir=${CMAKE_CURRENT_SOURCE_DIR}/libc
            --prefix=${musl_install_dir}
            --enable-wrapper=gcc ${musl_flags})
add_custom_target(init-libc ALL DEPENDS ${musl_config})

set(musl_specs ${musl_install_dir}/lib/musl-gcc.specs)
set(libc_specs ${CMAKE_BINARY_DIR}/musl-gcc.specs)
add_custom_command(
    COMMENT "Compiling musl out-of-tree..."
    OUTPUT ${libc_specs}
    COMMAND env "MAKEFLAGS=$(subst s,,$(MAKEFLAGS))" make -C ${musl_build_dir} -f ${CMAKE_CURRENT_SOURCE_DIR}/libc/Makefile install &&
            sed -e 's/crtbeginS\\.o/crtbegin.o/g' -e 's/crtendS\\.o/crtend.o/g' ${musl_specs} > ${libc_specs}
    DEPENDS init-libc)

add_custom_target(libc ALL DEPENDS ${libc_specs})

add_custom_target(clean-libc
    COMMAND ${CMAKE_COMMAND} -E remove_directory ${musl_build_dir}
    COMMAND ${CMAKE_COMMAND} -E remove_directory ${musl_install_dir}
    COMMAND ${CMAKE_COMMAND} -E remove -f ${libc_specs})
