get_property(kernel_image GLOBAL PROPERTY kernel_image_path)

set(boot_files
    "${kernel_image}"
    "config.txt"
    "firmware/armstub8-rpi4.bin"
    "firmware/bootcode.bin"
    "firmware/COPYING.linux"
    "firmware/fixup_cd.dat"
    "firmware/fixup.dat"
    "firmware/fixup4.dat"
    "firmware/fixup4cd.dat"
    "firmware/LICENCE.broadcom"
    "firmware/start_cd.elf"
    "firmware/start.elf"
    "firmware/start4.elf"
    "firmware/start4cd.elf")

get_property(fs_image GLOBAL PROPERTY fs_image_path)

set(gen_image_script "${CMAKE_SOURCE_DIR}/scripts/generate-image.py")

add_custom_command(
    OUTPUT sd.img
    BYPRODUCTS boot.img
    COMMAND ${gen_image_script} ${CMAKE_CURRENT_BINARY_DIR} ${fs_image} ${boot_files}
    DEPENDS kernel ${gen_image_script} ${boot_files} ${fs_image} fs-image
    WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR})

add_custom_target(sd-image ALL DEPENDS sd.img)

set_property(GLOBAL PROPERTY sd_image_path ${CMAKE_CURRENT_BINARY_DIR}/sd.img)
