#!/usr/bin/env python3

# TODO: generate filesystem image.

from os import system
import shutil
import struct
from pathlib import Path
from argparse import ArgumentParser

def sh(command):
    print(f'> {command}')
    assert system(command) == 0

def find_tool(name):
    for candidate in (shutil.which(name), f'/opt/homebrew/sbin/{name}', f'/opt/homebrew/bin/{name}', f'/usr/local/sbin/{name}'):
        if candidate and Path(candidate).exists():
            return candidate
    return None

sector_size = 512
n_sectors = 256 * 1024
boot_offset = 2048
n_boot_sectors = 128 * 1024
filesystem_offset = boot_offset + n_boot_sectors
n_filesystem_sectors = n_sectors - filesystem_offset

def write_mbr(target):
    # Standard 512-byte MBR matching sfdisk:
    # Partition 1: type 0x0c (W95 FAT32 LBA), LBA start=boot_offset, count=n_boot_sectors
    # Partition 2: type 0x83 (Linux), LBA start=filesystem_offset, count=n_filesystem_sectors
    mbr = bytearray(sector_size)
    p1 = struct.pack('<BBBBBBBBII', 0x00, 0xFE, 0xFF, 0xFF, 0x0C, 0xFE, 0xFF, 0xFF, boot_offset, n_boot_sectors)
    p2 = struct.pack('<BBBBBBBBII', 0x00, 0xFE, 0xFF, 0xFF, 0x83, 0xFE, 0xFF, 0xFF, filesystem_offset, n_filesystem_sectors)
    mbr[446:462] = p1
    mbr[462:478] = p2
    mbr[510:512] = b'\x55\xAA'
    with open(target, 'r+b') as f:
        f.seek(0)
        f.write(mbr)

def generate_boot_image(target, files):
    sh(f'dd if=/dev/zero of={target} seek={n_boot_sectors - 1} bs={sector_size} count=1')

    # "-F 32" specifies FAT32.
    # "-s 1" specifies one sector per cluster so that we can create a smaller one.
    mkfs_vfat = find_tool('mkfs.vfat') or 'mkfs.vfat'
    mcopy = find_tool('mcopy') or 'mcopy'
    sh(f'{mkfs_vfat} -F 32 -s 1 {target}')

    # copy files into boot partition.
    for file in files:
        sh(f'{mcopy} -o -i {target} {file} ::{Path(file).name}')

def generate_sd_image(target, boot_image, fs_image):
    sh(f'dd if=/dev/zero of={target} seek={n_sectors - 1} bs={sector_size} count=1')

    sfdisk = find_tool('sfdisk')
    if sfdisk:
        boot_line = f'{boot_offset}, {n_boot_sectors * sector_size // 1024}K, c,'
        filesystem_line = f'{filesystem_offset}, {n_filesystem_sectors * sector_size // 1024}K, L,'
        sh(f'printf "{boot_line}\\n{filesystem_line}\\n" | {sfdisk} {target}')
    else:
        write_mbr(target)

    sh(f'dd if={boot_image} of={target} seek={boot_offset} conv=notrunc')
    sh(f'dd if={fs_image} of={target} seek={filesystem_offset} conv=notrunc')

if __name__ == '__main__':
    parser = ArgumentParser()
    parser.add_argument('root')
    parser.add_argument('fs_image')
    parser.add_argument('boot_files', nargs='*')

    args = parser.parse_args()
    boot_image = f'{args.root}/boot.img'
    sd_image = f'{args.root}/sd.img'
    fs_image = args.fs_image

    generate_boot_image(boot_image, args.boot_files)
    generate_sd_image(sd_image, boot_image, fs_image)
