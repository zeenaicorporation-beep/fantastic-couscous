# =============================================================================
# ComOS - Sistema Operacional Completo do Zero
# Documentação Principal (README)
# =============================================================================
# Autor: ComOS Development Team
# Licença: Proprietary
# Versão: 1.0
# =============================================================================

# ComOS - Sistema Operacional de Propósito Geral

## Visão Geral

ComOS é um sistema operacional desenvolvido completamente do zero, sem base em Linux, 
Windows ou BSD. Implementa todos os componentes essenciais de um SO moderno, incluindo 
kernel próprio, drivers, sistemas de arquivos, rede e interface gráfica.

## Características Principais

### Kernel
- Arquitetura x86_64 pura (modo longo)
- Gerenciamento de memória com paginação
- Escalonador de processos com prioridades
- Sistema de interrupções e exceções
- Syscalls POSIX-compatíveis

### Drivers
- Teclado PS/2 e USB HID
- Mouse PS/2 e USB HID  
- Vídeo VESA framebuffer
- Disco IDE, AHCI SATA, NVMe
- Rede Intel e Realtek
- USB XHCI/EHCI/UHCI
- Áudio HD Audio e AC'97

### Sistemas de Arquivos
- FAT32 (leitura/escrita)
- ext2 (leitura/escrita)
- ComFS (sistema próprio com journaling)
- Camada VFS unificada

### Rede
- Stack TCP/IP completo
- DHCP, DNS, HTTP/HTTPS
- Firewall básico
- Cliente/Servidor SSH

### Interface
- Shell de texto com comandos básicos
- Window manager gráfico
- Temas visuais modernos
- Suporte a múltiplos monitores

## Estrutura do Projeto

```
comos/
├── boot/               # Bootloader
│   ├── bootloader.asm  # Bootloader principal (BIOS/UEFI)
│   └── entry.asm       # Entry point assembly
├── kernel/             # Núcleo do sistema
│   ├── main.c          # Ponto de entrada do kernel
│   ├── memory.h        # Gerenciador de memória
│   ├── interrupt.h     # Sistema de interrupções
│   ├── scheduler.h     # Escalonador de processos
│   └── syscall.h       # Interface de syscalls
├── drivers/            # Drivers de dispositivo
│   ├── keyboard.h      # Driver de teclado
│   ├── mouse.h         # Driver de mouse
│   ├── video.h         # Driver de vídeo
│   ├── disk.h          # Driver de disco
│   ├── network/        # Drivers de rede
│   ├── usb/            # Stack USB
│   └── audio/          # Driver de áudio
├── fs/                 # Sistemas de arquivos
│   ├── vfs/            # Virtual File System
│   ├── fat32/          # Implementação FAT32
│   ├── ext2/           # Implementação ext2
│   └── comfs/          # ComFS proprietário
├── net/                # Stack de rede
│   ├── tcpip/          # TCP/IP stack
│   ├── dhcp/           # DHCP client
│   ├── dns/            # DNS resolver
│   ├── http/           # HTTP client/server
│   └── ssh/            # SSH client/server
├── apps/               # Aplicativos
│   ├── shell/          # Shell de texto
│   ├── gui/            # Interface gráfica
│   ├── comedit/        # Editor de texto
│   ├── combrowser/     # Navegador web
│   └── ...             # Outros aplicativos
├── lib/                # Bibliotecas
│   ├── c/              # Biblioteca C padrão
│   ├── string/         # Funções de string
│   └── memory/         # Funções de memória
├── tools/              # Ferramentas de desenvolvimento
│   ├── compiler/       # Compilador C
│   ├── assembler/      # Assembler
│   ├── linker/         # Linker
│   └── debugger/       # Debugger
├── docs/               # Documentação
├── build/              # Scripts de compilação
│   └── Makefile        # Build system principal
└── installer/          # Scripts de instalação
```

## Requisitos de Build

### Ferramentas Necessárias
- GCC (versão 9 ou superior)
- NASM (Netwide Assembler)
- GNU LD (Linker)
- GNU Objcopy
- QEMU (para testes)
- xorriso ou grub-mkrescue (para criar ISO)

### Instalação das Dependências

#### Ubuntu/Debian
```bash
sudo apt-get update
sudo apt-get install build-essential gcc nasm qemu-system-x86 xorriso grub-pc-bin
```

#### Fedora/RHEL
```bash
sudo dnf install gcc nasm qemu-system-x86 xorriso grub2-tools
```

#### Arch Linux
```bash
sudo pacman -S base-devel nasm qemu-full xorriso grub
```

#### macOS (com Homebrew)
```bash
brew install gcc nasm qemu xorriso grub
```

## Compilação

### Build Básico
```bash
cd comos/build
make all
```

### Targets Disponíveis
```bash
make all        # Compila tudo (padrão)
make clean      # Limpa arquivos de build
make iso        # Cria imagem ISO bootável
make img        # Cria imagem de disco
make run        # Executa no QEMU
make run-img    # Executa imagem de disco no QEMU
make debug      # Inicia QEMU com servidor GDB
make help       # Mostra ajuda
```

## Execução

### Via QEMU (Recomendado para Testes)
```bash
# Executar ISO
make run

# Executar imagem de disco
make run-img

# Com mais memória
qemu-system-x86_64 -cdrom ComOS.iso -m 1G

# Com suporte a KVM (aceleração)
qemu-system-x86_64 -cdrom ComOS.iso -enable-kvm -m 1G
```

### Hardware Real
1. Grave a ISO em um pendrive:
```bash
sudo dd if=ComOS.iso of=/dev/sdX bs=4M && sync
```

2. Configure a BIOS/UEFI para boot pelo USB

3. Instale no disco rígido usando o instalador

## Comandos do Shell

O ComOS inclui um shell de texto com os seguintes comandos:

```
ls [path]           - Listar arquivos
cd [path]           - Mudar diretório
cp src dest         - Copiar arquivos
mv src dest         - Mover arquivos
rm file             - Remover arquivo
mkdir path          - Criar diretório
cat file            - Mostrar conteúdo de arquivo
echo text           - Imprimir texto
ps                  - Listar processos
kill pid            - Terminar processo
help                - Mostrar ajuda
clear               - Limpar tela
reboot              - Reiniciar sistema
shutdown            - Desligar sistema
```

## API de Programação

### Exemplo de Programa "Hello World"
```c
#include <comos/syscall.h>

void _start(void) {
    const char* msg = "Hello, ComOS!\n";
    syscall(SYS_WRITE, 1, msg, 14);
    syscall(SYS_EXIT, 0);
}
```

### Compilação de Aplicativos
```bash
gcc -ffreestanding -nostdlib -m64 -o hello.bin hello.c
```

## Segurança

O ComOS implementa várias medidas de segurança:

- **ASLR**: Randomização de espaço de endereçamento
- **Stack Canaries**: Proteção contra buffer overflow
- **NX Bit**: Prevenção de execução de dados
- **Sistema de Permissões**: Users, groups, others
- **Firewall**: Filtragem de pacotes de rede

## Performance

Otimizações implementadas:

- Compilação com -O2/-O3
- Cache de páginas de memória
- Buffer de disco
- Suporte a SMP (múltiplos núcleos)
- I/O assíncrono

## Compatibilidade

- **Formato de Executáveis**: ELF64
- **Bibliotecas Dinâmicas**: .so próprio
- **Padrões**: POSIX básico compatível

## Contribuição

Para contribuir com o desenvolvimento:

1. Fork o repositório
2. Crie uma branch para sua feature
3. Faça commit das mudanças
4. Envie um pull request

## Licenciamento

ComOS é software proprietário. Todos os direitos reservados.

## Suporte

- **Documentação**: Veja a pasta /docs
- **Issue Tracker**: Reporte bugs e features
- **Fórum**: Comunidade de desenvolvedores

## Changelog

### Versão 1.0 (Atual)
- Kernel inicial funcional
- Bootloader BIOS/UEFI
- Drivers básicos (teclado, vídeo, disco)
- Shell de texto
- Sistemas de arquivos FAT32/ext2/ComFS
- Stack TCP/IP básico
- Interface gráfica simples

## Roadmap Futuro

- [ ] Suporte completo a USB 3.0
- [ ] Drivers de áudio completos
- [ ] Aceleração gráfica 3D
- [ ] Containers e virtualização
- [ ] Mais aplicativos
- [ ] Port para ARM64

## Créditos

Desenvolvido por ComOS Development Team.

---

**Nota**: Este é um sistema operacional educacional e de pesquisa. 
Não use em produção ou para tarefas críticas.
