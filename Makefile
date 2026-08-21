# ============================================================================
# Kerkil OS - Makefile
# ============================================================================
# Sistema de build para compilar o kernel, drivers e gerar ISO bootável
# ============================================================================

# Compiler e ferramentas
CC = gcc
LD = ld
NASM = nasm
OBJCOPY = objcopy
GRUB_MKRESCUE = grub-mkrescue

# Flags de compilação
CFLAGS = -std=gnu99 \
         -ffreestanding \
         -fno-stack-protector \
         -fno-pie \
         -nostdlib \
         -nodefaultlibs \
         -Wall \
         -Wextra \
         -Werror \
         -mno-red-zone \
         -mno-sse \
         -mno-sse2 \
         -mcmodel=large \
         -g \
         -O2 \
         -I./include

# Flags de assembly (NASM)
NASMFLAGS = -f elf64

# Flags do linker
LDFLAGS = -T linker.ld \
          -nostdlib \
          -shared \
          -Bsymbolic \
          -z max-page-size=0x1000

# Diretórios
BUILD_DIR = build
ISO_DIR = $(BUILD_DIR)/iso
BOOT_DIR = $(ISO_DIR)/boot/grub
SRC_DIR = src
INCLUDE_DIR = include
USER_PROGS_DIR = user_programs

# Arquivos fonte do kernel
KERNEL_ASM_SRC = $(SRC_DIR)/boot.asm \
                 $(SRC_DIR)/switch_context.asm

KERNEL_C_SRC = $(SRC_DIR)/kernel.c \
               $(SRC_DIR)/gdt.c \
               $(SRC_DIR)/idt.c \
               $(SRC_DIR)/pmm.c \
               $(SRC_DIR)/vmm.c \
               $(SRC_DIR)/scheduler.c \
               $(SRC_DIR)/vesa.c \
               $(SRC_DIR)/keyboard.c \
               $(SRC_DIR)/serial.c \
               $(SRC_DIR)/syscall.c \
               $(SRC_DIR)/vfs.c \
               $(SRC_DIR)/shell.c \
               $(SRC_DIR)/string.c

# Arquivos objeto
KERNEL_ASM_OBJ = $(KERNEL_ASM_SRC:$(SRC_DIR)/%.asm=$(BUILD_DIR)/%.o)
KERNEL_C_OBJ = $(KERNEL_C_SRC:$(SRC_DIR)/%.c=$(BUILD_DIR)/%.o)
KERNEL_OBJ = $(KERNEL_ASM_OBJ) $(KERNEL_C_OBJ)

# Binário do kernel
KERNEL_BIN = $(BUILD_DIR)/kernel.bin

# ISO final
ISO_FILE = kerkil.iso

# Programas de usuário
USER_PROGS = snake pong editor imgview mandelbrot

.PHONY: all clean run iso user_programs

# Alvo padrão
all: $(ISO_FILE)

# Regra principal: criar ISO
$(ISO_FILE): $(KERNEL_BIN) user_programs
	@echo "Criando estrutura da ISO..."
	@mkdir -p $(BOOT_DIR)
	@cp $(KERNEL_BIN) $(BOOT_DIR)/
	@echo "Criando menu.cfg do GRUB..."
	@echo "set timeout=5" > $(BOOT_DIR)/grub.cfg
	@echo "set default=0" >> $(BOOT_DIR)/grub.cfg
	@echo "" >> $(BOOT_DIR)/grub.cfg
	@echo "menuentry 'Kerkil OS' {" >> $(BOOT_DIR)/grub.cfg
	@echo "    multiboot2 /boot/kernel.bin" >> $(BOOT_DIR)/grub.cfg
	@echo "    boot" >> $(BOOT_DIR)/grub.cfg
	@echo "}" >> $(BOOT_DIR)/grub.cfg
	@echo "Gerando ISO com grub-mkrescue..."
	@$(GRUB_MKRESCUE) -o $(ISO_FILE) $(ISO_DIR) 2>/dev/null || echo "AVISO: grub-mkrescue não encontrado. ISO não gerada."
	@echo "ISO gerada: $(ISO_FILE)"

# Linkar o kernel
$(KERNEL_BIN): $(KERNEL_OBJ)
	@echo "Linkando kernel..."
	@$(LD) $(LDFLAGS) -o $@ $^

# Compilar arquivos assembly
$(BUILD_DIR)/%.o: $(SRC_DIR)/%.asm
	@echo "NASM $<"
	@mkdir -p $(BUILD_DIR)
	@$(NASM) $(NASMFLAGS) -o $@ $<

# Compilar arquivos C
$(BUILD_DIR)/%.o: $(SRC_DIR)/%.c
	@echo "CC $<"
	@mkdir -p $(BUILD_DIR)
	@$(CC) $(CFLAGS) -c -o $@ $<

# Compilar programas de usuário
user_programs: $(USER_PROGS)

snake: $(USER_PROGS_DIR)/snake.c
	@echo "Compilando Snake..."
	@$(CC) -std=gnu99 -ffreestanding -nostdlib -fno-builtin -O2 -o $(BUILD_DIR)/snake $(USER_PROGS_DIR)/snake.c

pong: $(USER_PROGS_DIR)/pong.c
	@echo "Compilando Pong..."
	@$(CC) -std=gnu99 -ffreestanding -nostdlib -fno-builtin -O2 -o $(BUILD_DIR)/pong $(USER_PROGS_DIR)/pong.c

editor: $(USER_PROGS_DIR)/editor.c
	@echo "Compilando Editor..."
	@$(CC) -std=gnu99 -ffreestanding -nostdlib -fno-builtin -O2 -o $(BUILD_DIR)/editor $(USER_PROGS_DIR)/editor.c

imgview: $(USER_PROGS_DIR)/imgview.c
	@echo "Compilando Image Viewer..."
	@$(CC) -std=gnu99 -ffreestanding -nostdlib -fno-builtin -O2 -o $(BUILD_DIR)/imgview $(USER_PROGS_DIR)/imgview.c

mandelbrot: $(USER_PROGS_DIR)/mandelbrot.c
	@echo "Compilando Mandelbrot..."
	@$(CC) -std=gnu99 -ffreestanding -nostdlib -fno-builtin -O2 -o $(BUILD_DIR)/mandelbrot $(USER_PROGS_DIR)/mandelbrot.c

# Executar no QEMU
run: $(ISO_FILE)
	qemu-system-x86_64 -cdrom $(ISO_FILE) -m 512M -vga std -serial stdio -cpu max

# Executar com debug (GDB)
debug: $(ISO_FILE)
	qemu-system-x86_64 -cdrom $(ISO_FILE) -m 512M -vga std -serial stdio -cpu max -s -S

# Limpar arquivos de build
clean:
	@echo "Limpando..."
	@rm -rf $(BUILD_DIR)
	@rm -f $(ISO_FILE)
	@echo "Limpeza concluída."
