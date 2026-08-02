/**
 * ============================================================================
 * ComOS Disk Driver
 * drivers/disk.h
 * 
 * Driver de disco com suporte a IDE, AHCI SATA e NVMe
 * Interface unificada para operações de bloco
 * 
 * Autor: ComOS Development Team
 * Licença: Proprietary
 * ============================================================================
 */

#ifndef _COMOS_DRIVERS_DISK_H
#define _COMOS_DRIVERS_DISK_H

#include <stdint.h>
#include <stddef.h>

/* ============================================================================
 * Constants
 * ============================================================================ */

/* Maximum devices */
#define MAX_IDE_DEVICES     4
#define MAX_AHCI_PORTS      32
#define MAX_NVME_NAMESPACES 8
#define MAX_DISK_DEVICES    64

/* Sector size */
#define SECTOR_SIZE         512

/* ATA/ATAPI Commands */
#define ATA_CMD_READ_SECTORS        0x20
#define ATA_CMD_READ_SECTORS_EXT    0x24
#define ATA_CMD_WRITE_SECTORS       0x30
#define ATA_CMD_WRITE_SECTORS_EXT   0x34
#define ATA_CMD_READ_DMA            0xC8
#define ATA_CMD_WRITE_DMA           0xCA
#define ATA_CMD_READ_DMA_EXT        0x25
#define ATA_CMD_WRITE_DMA_EXT       0x35
#define ATA_CMD_IDENTIFY            0xEC
#define ATA_CMD_SET_FEATURES        0xEF
#define ATA_CMD_FLUSH               0xE7
#define ATA_CMD_FLUSH_EXT           0xEA
#define ATA_CMD_PACKET              0xA0
#define ATA_CMD_SMART               0xB0

/* ATA Status Register Bits */
#define ATA_SR_ERR      0x01
#define ATA_SR_IDX      0x02
#define ATA_SR_CORR     0x04
#define ATA_SR_DRQ      0x08
#define ATA_SR_DSC      0x10
#define ATA_SR_DF       0x20
#define ATA_SR_RDY      0x40
#define ATA_SR_BSY      0x80

/* ATA Device Register Bits */
#define ATA_DEV_MBS     0xA0
#define ATA_DEV_LBA     0x40
#define ATA_DEV_SLAVE   0x10

/* ATA Identify Word offsets */
#define ATA_IDENT_MODEL         27
#define ATA_IDENT_SERIAL        10
#define ATA_IDENT_CAPABILITIES  49
#define ATA_IDENT_FIELD_VALID   53
#define ATA_IDENT_MAX_LBA       60
#define ATA_IDENT_MAX_LBA_EXT   100

/* I/O Ports for Primary IDE */
#define IDE_PRIMARY_DATA        0x1F0
#define IDE_PRIMARY_ERROR       0x1F1
#define IDE_PRIMARY_SECCOUNT    0x1F2
#define IDE_PRIMARY_LBA_LOW     0x1F3
#define IDE_PRIMARY_LBA_MID     0x1F4
#define IDE_PRIMARY_LBA_HIGH    0x1F5
#define IDE_PRIMARY_DRIVE       0x1F6
#define IDE_PRIMARY_STATUS      0x1F7
#define IDE_PRIMARY_COMMAND     0x1F7

/* I/O Ports for Secondary IDE */
#define IDE_SECONDARY_DATA      0x170
#define IDE_SECONDARY_ERROR     0x171
#define IDE_SECONDARY_SECCOUNT  0x172
#define IDE_SECONDARY_LBA_LOW   0x173
#define IDE_SECONDARY_LBA_MID   0x174
#define IDE_SECONDARY_LBA_HIGH  0x175
#define IDE_SECONDARY_DRIVE     0x176
#define IDE_SECONDARY_STATUS    0x177
#define IDE_SECONDARY_COMMAND   0x177

/* Control Ports */
#define IDE_PRIMARY_CTRL        0x3F6
#define IDE_SECONDARY_CTRL      0x376

/* AHCI Constants */
#define AHCI_MEM_BAR            0x24
#define AHCI_GHC                0x00
#define AHCI_PI                 0x0C
#define AHCI_VS                 0x10
#define AHCI_PxCMD              0x18
#define AHCI_PxCTL              0x2C
#define AHCI_PxSSTS             0x28
#define AHCI_PxCI               0x34
#define AHCI_CMD_LIST_OFFSET    0x0000
#define AHCI_CMD_TBL_OFFSET     0x0080

/* AHCI Port Command Bits */
#define AHCI_PxCMD_ST       (1 << 0)
#define AHCI_PxCMD_FRE      (1 << 4)
#define AHCI_PxCMD_FR       (1 << 14)
#define AHCI_PxCMD_CR       (1 << 15)

/* AHCI Global Host Control */
#define AHCI_GHC_AHCI_EN    (1 << 31)
#define AHCI_GHC_IE         (1 << 1)
#define AHCI_GHC_MRSM       (1 << 2)

/* NVMe Constants */
#define NVME_ADMIN_QUEUE_SIZE       1024
#define NVME_IO_QUEUE_SIZE          4096
#define NVME_PAGE_SIZE              4096
#define NVME_LBA_SIZE               512

/* NVMe Opcodes */
#define NVME_OPC_CREATE_IO_SQ       0x00
#define NVME_OPC_GET_LOG_PAGE       0x02
#define NVME_OPC_DELETE_IO_SQ       0x04
#define NVME_OPC_CREATE_IO_CQ       0x05
#define NVME_OPC_DELETE_IO_CQ       0x06
#define NVME_OPC_IDENTIFY           0x06
#define NVME_OPC_ABORT_CMD          0x08
#define NVME_OPC_SET_FEATURES       0x09
#define NVME_OPC_GET_FEATURES       0x0A
#define NVME_OPC_ASYNC_EV_REQ       0x0C
#define NVME_OPC_NS_MGMT            0x0D
#define NVME_OPC_ACTIVATE_FW        0x10
#define NVME_OPC_DOWNLOAD_FW        0x11
#define NVME_OPC_FORMAT_NVM         0x80
#define NVME_OPC_SECURITY_SEND      0x81
#define NVME_OPC_SECURITY_RECV      0x82

/* Device types */
#define DISK_TYPE_NONE      0
#define DISK_TYPE_IDE       1
#define DISK_TYPE_ATAPI     2
#define DISK_TYPE_AHCI      3
#define DISK_TYPE_NVME      4

/* Device flags */
#define DISK_FLAG_PRESENT   0x01
#define DISK_FLAG_REMOVABLE 0x02
#define DISK_FLAG_DMA       0x04
#define DISK_FLAG_LBA48     0x08
#define DISK_FLAG_READONLY  0x10

/* ============================================================================
 * Type Definitions
 * ============================================================================ */

/**
 * @brief Disk device structure
 */
typedef struct {
    int id;                     /* Device ID */
    int type;                   /* Device type */
    int flags;                  /* Device flags */
    
    char model[41];             /* Model string */
    char serial[21];            /* Serial number */
    
    uint64_t size;              /* Size in sectors */
    uint64_t size_bytes;        /* Size in bytes */
    uint32_t cylinders;         /* Geometry */
    uint32_t heads;
    uint32_t sectors;
    
    /* I/O ports / MMIO */
    uint16_t io_base;           /* Base I/O port */
    uint16_t ctrl_base;         /* Control port */
    uint8_t irq;                /* IRQ line */
    void* mmio_base;            /* MMIO base address */
    
    /* DMA buffer */
    void* dma_buffer;           /* DMA-capable buffer */
    uint32_t dma_physical;      /* Physical address of DMA buffer */
    
    /* For AHCI */
    int ahci_port;              /* AHCI port number */
    void* cmd_list;             /* Command list */
    void* cmd_table;            /* Command table */
    
    /* For NVMe */
    void* sq;                   /* Submission queue */
    void* cq;                   /* Completion queue */
    uint32_t sq_head;
    uint32_t sq_tail;
    uint32_t cq_head;
} disk_device_t;

/**
 * @brief Partition entry (MBR style)
 */
typedef struct __attribute__((packed)) {
    uint8_t boot_indicator;     /* 0x80 = bootable */
    uint8_t start_head;
    uint8_t start_sector;
    uint8_t start_cylinder;
    uint8_t system_id;          /* Partition type */
    uint8_t end_head;
    uint8_t end_sector;
    uint8_t end_cylinder;
    uint32_t start_lba;         /* Starting LBA */
    uint32_t size_lba;          /* Size in sectors */
} mbr_partition_t;

/**
 * @brief MBR structure
 */
typedef struct __attribute__((packed)) {
    uint8_t bootstrap[446];     /* Bootstrap code */
    mbr_partition_t partitions[4];  /* Partition entries */
    uint16_t signature;         /* 0xAA55 */
} mbr_t;

/**
 * @brief GPT Header
 */
typedef struct __attribute__((packed)) {
    char signature[8];          /* "EFI PART" */
    uint32_t revision;
    uint32_t header_size;
    uint32_t crc32;
    uint32_t reserved;
    uint64_t current_lba;
    uint64_t backup_lba;
    uint64_t first_usable_lba;
    uint64_t last_usable_lba;
    uint8_t disk_guid[16];
    uint64_t partition_entry_lba;
    uint32_t num_partitions;
    uint32_t partition_entry_size;
    uint32_t partition_crc32;
} gpt_header_t;

/**
 * @brief GPT Partition Entry
 */
typedef struct __attribute__((packed)) {
    uint8_t type_guid[16];
    uint8_t unique_guid[16];
    uint64_t start_lba;
    uint64_t end_lba;
    uint64_t attributes;
    uint16_t name[36];
} gpt_partition_t;

/* ============================================================================
 * Function Prototypes - Initialization
 * ============================================================================ */

/**
 * @brief Initialize disk subsystem
 * @return Number of devices detected
 */
int disk_init(void);

/**
 * @brief Detect IDE devices
 * @return Number of IDE devices found
 */
int disk_detect_ide(void);

/**
 * @brief Detect AHCI controller and ports
 * @return Number of AHCI ports found
 */
int disk_detect_ahci(void);

/**
 * @brief Detect NVMe controllers
 * @return Number of NVMe namespaces found
 */
int disk_detect_nvme(void);

/* ============================================================================
 * Function Prototypes - Basic Operations
 * ============================================================================ */

/**
 * @brief Read sectors from disk
 * @param dev Disk device
 * @param lba Starting LBA
 * @param count Number of sectors
 * @param buffer Output buffer
 * @return 0 on success, -1 on error
 */
int disk_read(disk_device_t* dev, uint64_t lba, size_t count, void* buffer);

/**
 * @brief Write sectors to disk
 * @param dev Disk device
 * @param lba Starting LBA
 * @param count Number of sectors
 * @param buffer Input buffer
 * @return 0 on success, -1 on error
 */
int disk_write(disk_device_t* dev, uint64_t lba, size_t count, const void* buffer);

/**
 * @brief Flush disk cache
 * @param dev Disk device
 * @return 0 on success, -1 on error
 */
int disk_flush(disk_device_t* dev);

/**
 * @brief Get disk device by ID
 * @param id Device ID
 * @return Pointer to device, or NULL if not found
 */
disk_device_t* disk_get_device(int id);

/**
 * @brief Get number of disk devices
 * @return Number of devices
 */
int disk_get_count(void);

/**
 * @brief List all disk devices
 * @param buf Buffer to store list
 * @param size Buffer size
 * @return Number of characters written
 */
int disk_list(char* buf, size_t size);

/* ============================================================================
 * Function Prototypes - Low-level IDE
 * ============================================================================ */

/**
 * @brief Select IDE drive
 * @param dev IDE device
 * @param slave 0 for master, 1 for slave
 */
void ide_select_drive(disk_device_t* dev, int slave);

/**
 * @brief Wait for IDE drive to be ready
 * @param dev IDE device
 * @return 0 on success, -1 on timeout
 */
int ide_wait_ready(disk_device_t* dev);

/**
 * @brief Send ATA command
 * @param dev IDE device
 * @param command Command byte
 * @param lba LBA address
 * @param count Sector count
 */
void ide_send_command(disk_device_t* dev, uint8_t command, uint64_t lba, uint8_t count);

/**
 * @brief Identify IDE device
 * @param dev IDE device
 * @return 0 if successful, -1 if no device
 */
int ide_identify(disk_device_t* dev);

/* ============================================================================
 * Function Prototypes - AHCI
 * ============================================================================ */

/**
 * @brief Initialize AHCI port
 * @param port Port number
 * @return 0 on success, -1 on error
 */
int ahci_init_port(int port);

/**
 * @brief AHCI read sectors
 * @param port AHCI port
 * @param lba Starting LBA
 * @param count Number of sectors
 * @param buffer Output buffer
 * @return 0 on success, -1 on error
 */
int ahci_read(int port, uint64_t lba, size_t count, void* buffer);

/**
 * @brief AHCI write sectors
 * @param port AHCI port
 * @param lba Starting LBA
 * @param count Number of sectors
 * @param buffer Input buffer
 * @return 0 on success, -1 on error
 */
int ahci_write(int port, uint64_t lba, size_t count, const void* buffer);

/* ============================================================================
 * Function Prototypes - NVMe
 * ============================================================================ */

/**
 * @brief Initialize NVMe controller
 * @param bar BAR address
 * @return 0 on success, -1 on error
 */
int nvme_init_controller(void* bar);

/**
 * @brief NVMe identify namespace
 * @param ns Namespace ID
 * @param buffer Output buffer
 * @return 0 on success, -1 on error
 */
int nvme_identify_ns(uint32_t ns, void* buffer);

/**
 * @brief NVMe read
 * @param ns Namespace ID
 * @param lba Starting LBA
 * @param count Number of LBAs
 * @param buffer Output buffer
 * @return 0 on success, -1 on error
 */
int nvme_read(uint32_t ns, uint64_t lba, size_t count, void* buffer);

/**
 * @brief NVMe write
 * @param ns Namespace ID
 * @param lba Starting LBA
 * @param count Number of LBAs
 * @param buffer Input buffer
 * @return 0 on success, -1 on error
 */
int nvme_write(uint32_t ns, uint64_t lba, size_t count, const void* buffer);

/* ============================================================================
 * Function Prototypes - Partition
 * ============================================================================ */

/**
 * @brief Read MBR from disk
 * @param dev Disk device
 * @param mbr Output: MBR structure
 * @return 0 on success, -1 on error
 */
int partition_read_mbr(disk_device_t* dev, mbr_t* mbr);

/**
 * @brief Read GPT from disk
 * @param dev Disk device
 * @param gpt Output: GPT header
 * @param entries Output: Partition entries
 * @param max_entries Maximum entries to read
 * @return Number of partitions, or -1 on error
 */
int partition_read_gpt(disk_device_t* dev, gpt_header_t* gpt, gpt_partition_t* entries, int max_entries);

/**
 * @brief Parse partition table
 * @param dev Disk device
 * @return Number of partitions found
 */
int partition_parse(disk_device_t* dev);

#endif /* _COMOS_DRIVERS_DISK_H */
