/*
 * ZYOS Hardware Drivers
 * Comprehensive Hardware Abstraction Layer
 */

#include "core/types.h"
#include "drivers/hardware.h"

// PCI Device Management
typedef struct pci_device {
    u16 vendor_id;
    u16 device_id;
    u16 command;
    u16 status;
    u8 revision_id;
    u8 prog_if;
    u8 subclass;
    u8 class_code;
    u8 cache_line_size;
    u8 latency_timer;
    u8 header_type;
    u8 bist;
    u32 bar[6];
    u16 subsystem_vendor_id;
    u16 subsystem_id;
    u32 expansion_rom_base;
    u8 interrupt_line;
    u8 interrupt_pin;
} pci_device_t;

static pci_device_t pci_devices[256];
static u32 pci_device_count = 0;

void hw_initialize(void) {
    log_info("Initializing hardware...");
    
    // Initialize CPU features
    cpu_initialize();
    
    // Initialize interrupt controller
    pic_initialize();
    
    // Initialize APIC for multi-core
    apic_initialize();
    
    // Detect and initialize PCI devices
    pci_scan_bus();
    
    // Initialize memory-mapped I/O
    mmio_initialize();
    
    // Setup DMA controllers
    dma_initialize();
    
    // Initialize timers
    timer_initialize();
    
    log_info("Hardware initialization complete");
}

void cpu_initialize(void) {
    log_info("CPU: Detecting processor features...");
    
    // Enable FPU
    enable_fpu();
    
    // Enable SSE
    enable_sse();
    
    // Enable PAE if available
    if (has_pae()) {
        enable_pae();
        log_info("CPU: PAE enabled");
    }
    
    // Enable NX bit if available
    if (has_nx()) {
        enable_nx();
        log_info("CPU: NX bit enabled");
    }
    
    // Detect CPU cores
    u32 core_count = detect_cpu_cores();
    log_info("CPU: %d core(s) detected", core_count);
}

void pic_initialize(void) {
    log_info("PIC: Initializing Programmable Interrupt Controller...");
    
    // Remap PIC IRQs to 0x20-0x2F
    outb(0x20, 0x11);
    outb(0xA0, 0x11);
    outb(0x21, 0x20);
    outb(0xA1, 0x28);
    outb(0x21, 0x04);
    outb(0xA1, 0x02);
    outb(0x21, 0x01);
    outb(0xA1, 0x01);
    
    // Mask all interrupts initially
    outb(0x21, 0xFF);
    outb(0xA1, 0xFF);
}

void apic_initialize(void) {
    log_info("APIC: Initializing Advanced PIC...");
    
    // Detect APIC presence
    if (!has_apic()) {
        log_warning("APIC: Not available, using legacy PIC");
        return;
    }
    
    // Enable local APIC
    enable_local_apic();
    
    // Setup I/O APIC
    setup_io_apic();
}

void pci_scan_bus(void) {
    log_info("PCI: Scanning bus for devices...");
    
    pci_device_count = 0;
    
    // Scan all buses, devices, and functions
    for (u32 bus = 0; bus < 8; bus++) {
        for (u32 device = 0; device < 32; device++) {
            for (u32 function = 0; function < 8; function++) {
                u16 vendor_id = pci_read_word(bus, device, function, 0x00);
                
                if (vendor_id != 0xFFFF) {
                    pci_device_t* dev = &pci_devices[pci_device_count++];
                    dev->vendor_id = vendor_id;
                    dev->device_id = pci_read_word(bus, device, function, 0x02);
                    dev->class_code = pci_read_byte(bus, device, function, 0x0B);
                    dev->subclass = pci_read_byte(bus, device, function, 0x0A);
                    
                    // Read BARs
                    for (u32 i = 0; i < 6; i++) {
                        dev->bar[i] = pci_read_dword(bus, device, function, 0x10 + (i * 4));
                    }
                    
                    log_debug("PCI: Found device %04X:%04X", vendor_id, dev->device_id);
                }
            }
        }
    }
    
    log_info("PCI: %d device(s) found", pci_device_count);
}

void mmio_initialize(void) {
    log_info("MMIO: Initializing Memory-Mapped I/O...");
    // Setup MMIO regions
}

void dma_initialize(void) {
    log_info("DMA: Initializing Direct Memory Access controllers...");
    // Setup DMA channels
}

void timer_initialize(void) {
    log_info("TIMER: Initializing system timers...");
    
    // Setup PIT (Programmable Interval Timer)
    pit_set_frequency(1000); // 1kHz
    
    // Setup HPET if available
    if (hpet_detect()) {
        hpet_initialize();
        log_info("TIMER: HPET enabled");
    }
    
    // Setup Local APIC timer for each core
    apic_timer_initialize();
}

// PCI access functions
u32 pci_read_dword(u32 bus, u32 device, u32 function, u32 offset) {
    u32 address = (bus << 16) | (device << 11) | (function << 8) | (offset & 0xFC);
    outl(0xCF8, 0x80000000 | address);
    return inl(0xCFC);
}

u16 pci_read_word(u32 bus, u32 device, u32 function, u32 offset) {
    u32 address = (bus << 16) | (device << 11) | (function << 8) | (offset & 0xFE);
    outl(0xCF8, 0x80000000 | address);
    return (inw(0xCFC + (offset & 2)) >> ((offset & 1) * 8)) & 0xFFFF;
}

u8 pci_read_byte(u32 bus, u32 device, u32 function, u32 offset) {
    u32 address = (bus << 16) | (device << 11) | (function << 8) | offset;
    outl(0xCF8, 0x80000000 | address);
    return (inl(0xCFC) >> ((offset & 3) * 8)) & 0xFF;
}

void pci_write_dword(u32 bus, u32 device, u32 function, u32 offset, u32 value) {
    u32 address = (bus << 16) | (device << 11) | (function << 8) | (offset & 0xFC);
    outl(0xCF8, 0x80000000 | address);
    outl(0xCFC, value);
}

// Port I/O functions
inline void outb(u16 port, u8 value) {
    __asm__ volatile ("outb %0, %1" : : "a"(value), "Nd"(port));
}

inline u8 inb(u16 port) {
    u8 ret;
    __asm__ volatile ("inb %1, %0" : "=a"(ret) : "Nd"(port));
    return ret;
}

inline void outw(u16 port, u16 value) {
    __asm__ volatile ("outw %0, %1" : : "a"(value), "Nd"(port));
}

inline u16 inw(u16 port) {
    u16 ret;
    __asm__ volatile ("inw %1, %0" : "=a"(ret) : "Nd"(port));
    return ret;
}

inline void outl(u16 port, u32 value) {
    __asm__ volatile ("outl %0, %1" : : "a"(value), "Nd"(port));
}

inline u32 inl(u16 port) {
    u32 ret;
    __asm__ volatile ("inl %1, %0" : "=a"(ret) : "Nd"(port));
    return ret;
}
