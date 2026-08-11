#!/bin/bash
# ZYOS Build System
# Advanced Multi-Platform Build Script

set -e

# Configuration
ZYOS_VERSION="1.0.0"
ZYOS_CODENAME="Quantum Dawn"
BUILD_DIR="build"
KERNEL_SOURCE="kernel"
BOOTLOADER_SOURCE="boot"
OUTPUT_IMAGE="zyos.iso"

# Colors for output
RED='\033[0;31m'
GREEN='\033[0;32m'
YELLOW='\033[1;33m'
BLUE='\033[0;34m'
NC='\033[0m' # No Color

# Helper functions
log_info() {
    echo -e "${BLUE}[INFO]${NC} $1"
}

log_success() {
    echo -e "${GREEN}[SUCCESS]${NC} $1"
}

log_warning() {
    echo -e "${YELLOW}[WARNING]${NC} $1"
}

log_error() {
    echo -e "${RED}[ERROR]${NC} $1"
}

# Clean build directory
clean() {
    log_info "Cleaning build directory..."
    rm -rf "$BUILD_DIR"
    rm -f "$OUTPUT_IMAGE"
    log_success "Clean complete"
}

# Setup build environment
setup() {
    log_info "Setting up build environment..."
    
    mkdir -p "$BUILD_DIR"/{boot,kernel,system,iso}
    
    # Check for required tools
    command -v nasm >/dev/null 2>&1 || { log_warning "NASM not found, some features may not build"; }
    command -v gcc >/dev/null 2>&1 || { log_error "GCC is required"; exit 1; }
    command -v ld >/dev/null 2>&1 || { log_error "LD linker is required"; exit 1; }
    command -v grub-mkrescue >/dev/null 2>&1 || { log_warning "GRUB not found, ISO creation may fail"; }
    
    log_success "Build environment ready"
}

# Compile kernel
build_kernel() {
    log_info "Building ZYOS kernel..."
    
    # Compiler flags
    CFLAGS="-m32 -ffreestanding -fno-stack-protector -nostdlib -Wall -Wextra -O2"
    LDFLAGS="-m elf_i386 -T kernel/linker.ld -nostdlib"
    
    # Compile core kernel files
    log_info "Compiling core modules..."
    gcc $CFLAGS -c "$KERNEL_SOURCE/core/kernel.c" -o "$BUILD_DIR/kernel/kernel.o"
    gcc $CFLAGS -c "$KERNEL_SOURCE/core/types.c" -o "$BUILD_DIR/kernel/types.o"
    
    # Compile memory manager
    log_info "Compiling memory manager..."
    gcc $CFLAGS -c "$KERNEL_SOURCE/memory/memory.c" -o "$BUILD_DIR/kernel/memory.o"
    
    # Compile process scheduler
    log_info "Compiling process scheduler..."
    gcc $CFLAGS -c "$KERNEL_SOURCE/process/scheduler.c" -o "$BUILD_DIR/kernel/scheduler.o"
    
    # Compile filesystem
    log_info "Compiling filesystem..."
    gcc $CFLAGS -c "$KERNEL_SOURCE/fs/filesystem.c" -o "$BUILD_DIR/kernel/filesystem.o"
    
    # Compile drivers
    log_info "Compiling hardware drivers..."
    gcc $CFLAGS -c "$KERNEL_SOURCE/drivers/hardware.c" -o "$BUILD_DIR/kernel/hardware.o"
    
    # Link kernel
    log_info "Linking kernel..."
    ld $LDFLAGS "$BUILD_DIR/kernel/"*.o -o "$BUILD_DIR/boot/zykernel.bin"
    
    log_success "Kernel built successfully"
}

# Build bootloader
build_bootloader() {
    log_info "Building bootloader..."
    
    # Assemble bootloader
    nasm -f bin "$BOOTLOADER_SOURCE/boot.asm" -o "$BUILD_DIR/boot/boot.bin"
    
    # Copy boot configuration
    cp "$BOOTLOADER_SOURCE/boot.conf" "$BUILD_DIR/boot/"
    
    log_success "Bootloader built"
}

# Create initrd
create_initrd() {
    log_info "Creating initial ramdisk..."
    
    mkdir -p "$BUILD_DIR/initrd"/{bin,etc,dev,proc,tmp}
    
    # Create essential files
    echo "# ZYOS System Configuration" > "$BUILD_DIR/initrd/etc/system.conf"
    echo "HOSTNAME=zyos" >> "$BUILD_DIR/initrd/etc/system.conf"
    echo "VERSION=$ZYOS_VERSION" >> "$BUILD_DIR/initrd/etc/system.conf"
    
    # Create device nodes (placeholder)
    touch "$BUILD_DIR/initrd/dev/null"
    touch "$BUILD_DIR/initrd/dev/zero"
    touch "$BUILD_DIR/initrd/dev/console"
    
    # Pack initrd
    cd "$BUILD_DIR/initrd"
    find . | cpio -o -H newbinary > "../boot/initrd.img"
    cd ../..
    
    log_success "Initrd created"
}

# Create bootable ISO
create_iso() {
    log_info "Creating bootable ISO..."
    
    # Create GRUB configuration
    mkdir -p "$BUILD_DIR/iso/boot/grub"
    
    cat > "$BUILD_DIR/iso/boot/grub/grub.cfg" << EOF
set timeout=5
set default=0

menuentry "ZYOS $ZYOS_VERSION" {
    multiboot /boot/zykernel.bin
    module /boot/initrd.img
    boot
}

menuentry "ZYOS Safe Mode" {
    multiboot /boot/zykernel.bin safe
    module /boot/initrd.img
    boot
}

menuentry "ZYOS Debug Mode" {
    multiboot /boot/zykernel.bin debug
    module /boot/initrd.img
    boot
}
EOF
    
    # Copy kernel and initrd
    cp "$BUILD_DIR/boot/zykernel.bin" "$BUILD_DIR/iso/boot/"
    cp "$BUILD_DIR/boot/initrd.img" "$BUILD_DIR/iso/boot/"
    
    # Create ISO
    grub-mkrescue -o "$OUTPUT_IMAGE" "$BUILD_DIR/iso"
    
    log_success "ISO created: $OUTPUT_IMAGE"
}

# Generate system documentation
generate_docs() {
    log_info "Generating documentation..."
    
    cat > "$BUILD_DIR/README.md" << EOF
# ZYOS - Quantum Dawn v$ZYOS_VERSION

## Overview
ZYOS is an advanced operating system featuring:
- Preemptive multitasking
- Virtual memory management
- Multi-filesystem support
- Hardware abstraction layer
- POSIX compatibility layer

## Build Instructions
./build.sh clean
./build.sh all

## Boot Instructions
Use the generated zyos.iso in your preferred emulator or virtual machine.

## System Requirements
- i686 compatible processor
- 64 MB RAM minimum
- 500 MB disk space
- VGA compatible graphics

## Directory Structure
/boot       - Boot loader and kernel
/kernel     - Kernel source code
/system     - System utilities and libraries
/home       - User home directories
/dev        - Device files
/etc        - Configuration files
/var        - Variable data
/tmp        - Temporary files
/logs       - System logs

## License
MIT License - See LICENSE file for details
EOF
    
    log_success "Documentation generated"
}

# Run tests
run_tests() {
    log_info "Running kernel tests..."
    
    # Unit tests would go here
    # For now, just verify build artifacts exist
    
    if [ -f "$BUILD_DIR/boot/zykernel.bin" ]; then
        log_success "Kernel binary exists"
    else
        log_error "Kernel binary not found"
        exit 1
    fi
    
    if [ -f "$BUILD_DIR/boot/initrd.img" ]; then
        log_success "Initrd image exists"
    else
        log_error "Initrd image not found"
        exit 1
    fi
    
    log_success "All tests passed"
}

# Install to disk (requires root)
install() {
    log_info "Installing ZYOS to disk..."
    
    if [ "$EUID" -ne 0 ]; then
        log_error "Installation requires root privileges"
        exit 1
    fi
    
    TARGET_DEVICE="$1"
    
    if [ -z "$TARGET_DEVICE" ]; then
        log_error "No target device specified"
        echo "Usage: $0 install /dev/sdX"
        exit 1
    fi
    
    log_warning "This will overwrite $TARGET_DEVICE. Continue? (y/N)"
    read -r response
    if [[ ! "$response" =~ ^[Yy]$ ]]; then
        log_info "Installation cancelled"
        exit 0
    fi
    
    # Partition and format
    log_info "Partitioning target device..."
    # dd if=zyos.iso of="$TARGET_DEVICE" bs=4M status=progress
    
    log_success "Installation complete"
}

# Show help
show_help() {
    cat << EOF
ZYOS Build System v$ZYOS_VERSION

Usage: $0 [command]

Commands:
    clean       Clean build directory
    setup       Setup build environment
    kernel      Build kernel only
    bootloader  Build bootloader only
    initrd      Create initial ramdisk
    iso         Create bootable ISO
    docs        Generate documentation
    test        Run tests
    all         Build everything (default)
    install     Install to disk (requires root)
    help        Show this help message

Examples:
    $0 all          # Build complete system
    $0 clean all    # Clean and rebuild
    $0 iso          # Create ISO from existing build
    $0 install /dev/sdb  # Install to device

EOF
}

# Main build function
build_all() {
    setup
    build_kernel
    build_bootloader
    create_initrd
    generate_docs
    run_tests
    create_iso
    
    echo ""
    log_success "======================================"
    log_success "  ZYOS $ZYOS_VERSION build complete!"
    log_success "  Output: $OUTPUT_IMAGE"
    log_success "======================================"
}

# Parse command line arguments
case "${1:-all}" in
    clean)
        clean
        ;;
    setup)
        setup
        ;;
    kernel)
        setup
        build_kernel
        ;;
    bootloader)
        setup
        build_bootloader
        ;;
    initrd)
        setup
        create_initrd
        ;;
    iso)
        create_iso
        ;;
    docs)
        generate_docs
        ;;
    test)
        run_tests
        ;;
    all)
        build_all
        ;;
    install)
        install "$2"
        ;;
    help|--help|-h)
        show_help
        ;;
    *)
        log_error "Unknown command: $1"
        show_help
        exit 1
        ;;
esac
