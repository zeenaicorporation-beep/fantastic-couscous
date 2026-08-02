/**
 * ============================================================================
 * ComOS System Calls Interface
 * kernel/syscall.h
 * 
 * Interface de syscalls para aplicativos em user space
 * Implementa: read, write, open, close, exec, fork, exit, etc.
 * 
 * Autor: ComOS Development Team
 * Licença: Proprietary
 * ============================================================================
 */

#ifndef _COMOS_KERNEL_SYSCALL_H
#define _COMOS_KERNEL_SYSCALL_H

#include <stdint.h>
#include <stddef.h>

/* ============================================================================
 * Syscall Numbers
 * ============================================================================ */

/* File operations */
#define SYS_READ            0
#define SYS_WRITE           1
#define SYS_OPEN            2
#define SYS_CLOSE           3
#define SYS_STAT            4
#define SYS_FSTAT           5
#define SYS_LSEEK           6
#define SYS_IOCTL           7
#define SYS_FCNTL           8
#define SYS_DUP             9
#define SYS_DUP2            10
#define SYS_GETCWD          11
#define SYS_CHDIR           12
#define SYS_RENAME          13
#define SYS_MKDIR           14
#define SYS_RMDIR           15
#define SYS_UNLINK          16
#define SYS_LINK            17
#define SYS_SYMLINK         18
#define SYS_READLINK        19
#define SYS_ACCESS          20
#define SYS_TRUNCATE        21
#define SYS_FTRUNCATE       22
#define SYS_FSYNC           23
#define SYS_FDATASYNC       24
#define SYS_READV           25
#define SYS_WRITEV          26
#define SYS_PIPE            27
#define SYS_POLL            28
#define SYS_SELECT          29

/* Process management */
#define SYS_EXIT            30
#define SYS_FORK            31
#define SYS_VFORK           32
#define SYS_EXECVE          33
#define SYS_WAIT4           34
#define SYS_WAITPID         35
#define SYS_GETPID          36
#define SYS_GETPPID         37
#define SYS_GETUID          38
#define SYS_GETEUID         39
#define SYS_GETGID          40
#define SYS_GETEGID         41
#define SYS_SETUID          42
#define SYS_SETEUID         43
#define SYS_SETGID          44
#define SYS_SETEGID         45
#define SYS_GETPGID         46
#define SYS_SETPGID         47
#define SYS_GETSID          48
#define SYS_SETSID          49
#define SYS_SETREUID        50
#define SYS_SETREGID        51
#define SYS_GETGROUPS       52
#define SYS_SETGROUPS       53
#define SYS_SETPRIORITY     54
#define SYS_GETPRIORITY     55
#define SYS_NICE            56

/* Memory management */
#define SYS_BRK             60
#define SYS_SBRK            61
#define SYS_MMAP            62
#define SYS_MUNMAP          63
#define SYS_MPROTECT        64
#define SYS_MREMAP          65
#define SYS_MADVISE         66
#define SYS_MINCORE         67
#define SYS_MLOCK           68
#define SYS_MUNLOCK         69
#define SYS_MLOCKALL        70
#define SYS_MUNLOCKALL      71

/* Signal handling */
#define SYS_SIGNAL          80
#define SYS_SIGACTION       81
#define SYS_SIGPROCMASK     82
#define SYS_SIGPENDING      83
#define SYS_SIGSUSPEND      84
#define SYS_SIGRETURN       85
#define SYS_KILL            86
#define SYS_TKILL           87
#define SYS_TGKILL          88
#define SYS_RT_SIGQUEUEINFO 89

/* Time functions */
#define SYS_TIME            90
#define SYS_GETTIMEOFDAY    91
#define SYS_SETTIMEOFDAY    92
#define SYS_NANOSLEEP       93
#define SYS_CLOCK_GETTIME   94
#define SYS_CLOCK_SETTIME   95
#define SYS_CLOCK_GETRES    96
#define SYS_ALARM           97
#define SYS_PAUSE           98

/* IPC */
#define SYS_SOCKET          100
#define SYS_BIND            101
#define SYS_CONNECT         102
#define SYS_LISTEN          103
#define SYS_ACCEPT          104
#define SYS_SEND            105
#define SYS_RECV            106
#define SYS_SENDTO          107
#define SYS_RECVFROM        108
#define SYS_SHUTDOWN        109
#define SYS_GETSOCKOPT      110
#define SYS_SETSOCKOPT      111
#define SYS_GETPEERNAME     112
#define SYS_GETSOCKNAME     113
#define SYS_SOCKETPAIR      114
#define SYS_SENDMSG         115
#define SYS_RECVMSG         116

/* Misc */
#define SYS_UNAME           120
#define SYS_SYSINFO         121
#define SYS_GETRUSAGE       122
#define SYS_UMASK           123
#define SYS_CHMOD           124
#define SYS_FCHMOD          125
#define SYS_CHOWN           126
#define SYS_FCHOWN          127
#define SYS_LCHOWN          128
#define SYS_UTIME           129
#define SYS_UTIMES          130
#define SYS_PREAD           131
#define SYS_PWRITE          132
#define SYS_READAHEAD       133
#define SYS_SYNC            134
#define SYS_ACCT            135
#define SYS_CAPGET          136
#define SYS_CAPSET          137
#define SYS_PERSONALITY     138
#define SYS_PTRACE          139
#define SYS_IOPERM          140
#define SYS_IOPL            141
#define SYS_CREATE_MODULE   142
#define SYS_INIT_MODULE     143
#define SYS_DELETE_MODULE   144
#define SYS_QUERY_MODULE    145
#define SYS_SYSLOG          146
#define SYS_REBOOT          147
#define SYS_SWAPON          148
#define SYS_SWAPOFF         149
#define SYS_MOUNT           150
#define SYS_UMOUNT2         151
#define SYS_OLDUMOUNT       152
#define SYS_TRUNCATE64      153
#define SYS_FTRUNCATE64     154
#define SYS_STAT64          155
#define SYS_LSTAT64         156
#define SYS_FSTAT64         157
#define SYS_GETDENTS64      158
#define SYS_GETTID          159
#define SYS_SET_TID_ADDRESS 160
#define SYS_FUTEX           161
#define SYS_SCHED_YIELD     162
#define SYS_SCHED_GETAFFINITY 163
#define SYS_SCHED_SETAFFINITY 164
#define SYS_TIMER_CREATE    165
#define SYS_TIMER_DELETE    166
#define SYS_TIMER_GETOVERRUN 167
#define SYS_TIMER_SETTIME   168
#define SYS_TIMER_GETTIME   169
#define SYS_CLOCK_NANOSLEEP 170
#define SYS_EPOLL_CREATE    171
#define SYS_EPOLL_CTL       172
#define SYS_EPOLL_WAIT      173
#define SYS_INOTIFY_INIT    174
#define SYS_INOTIFY_ADD_WATCH 175
#define SYS_INOTIFY_RM_WATCH 176
#define SYS_OPENAT          177
#define SYS_MKDIRAT         178
#define SYS_MKNODAT         179
#define SYS_FCHOWNAT        180
#define SYS_FUTIMESAT       181
#define SYS_NEWFSTATAT      182
#define SYS_UNLINKAT        183
#define SYS_RENAMEAT        184
#define SYS_LINKAT          185
#define SYS_SYMLINKAT       186
#define SYS_READLINKAT      187
#define SYS_FCHMODAT        188
#define SYS_FACCESSAT       189
#define SYS_PSELECT6        190
#define SYS_PPOLL           191
#define SYS_SPLICE          192
#define SYS_TEE             193
#define SYS_VMSPLICE        194
#define SYS_UTIMENSAT       195
#define SYS_SIGNALFD        196
#define SYS_TIMERFD_CREATE  197
#define SYS_EVENTFD         198
#define SYS_FALLOCATE       199
#define SYS_TIMERFD_SETTIME 200
#define SYS_TIMERFD_GETTIME 201
#define SYS_ACCEPT4         202
#define SYS_SIGNALFD4       203
#define SYS_EVENTFD2        204
#define SYS_EPOLL_CREATE1   205
#define SYS_DUP3            206
#define SYS_PIPE2           207
#define SYS_INOTIFY_INIT1   208
#define SYS_PREADV          209
#define SYS_PWRITEV         210
#define SYS_RT_TGSIGQUEUEINFO 211
#define SYS_PERF_EVENT_OPEN 212
#define SYS_RECVMMSG        213
#define SYS_FANOTIFY_INIT   214
#define SYS_FANOTIFY_MARK   215
#define SYS_PRLIMIT64       216
#define SYS_NAME_TO_HANDLE_AT 217
#define SYS_OPEN_BY_HANDLE_AT 218
#define SYS_SYNCFS          219
#define SYS_SENDMMSG        220
#define SYS_SETNS           221
#define SYS_PROCESS_VM_READV 222
#define SYS_PROCESS_VM_WRITEV 223
#define SYS_KCMP            224
#define SYS_FINIT_MODULE    225
#define SYS_SCHED_SETATTR   226
#define SYS_SCHED_GETATTR   227
#define SYS_RENAMEAT2       228
#define SYS_SECCOMP         229
#define SYS_GETRANDOM       230
#define SYS_MEMFD_CREATE    231
#define SYS_BPF             232
#define SYS_EXECVEAT        233
#define SYS_USERFAULTFD     234
#define SYS_MEMBARRIER      235
#define SYS_MLOCK2          236
#define SYS_COPY_FILE_RANGE 237
#define SYS_PREADV2         238
#define SYS_PWRITEV2        239
#define SYS_STATX           240
#define SYS_IO_PGETEVENTS   241
#define SYS_RSEQ            242
#define SYS_PIDFD_SEND_SIGNAL 243
#define SYS_IO_URING_SETUP  244
#define SYS_IO_URING_ENTER  245
#define SYS_IO_URING_REGISTER 246
#define SYS_OPEN_TREE       247
#define SYS_MOVE_MOUNT      248
#define SYS_FSOPEN          249
#define SYS_FSCONFIG        250
#define SYS_FSMOUNT         251
#define SYS_FSPICK          252
#define SYS_PIDFD_OPEN      253
#define SYS_CLONE3          254
#define SYS_CLOSE_RANGE     255

/* ComOS-specific syscalls */
#define SYS_COMOS_BASE      500
#define SYS_YIELD           (SYS_COMOS_BASE + 0)
#define SYS_SLEEP           (SYS_COMOS_BASE + 1)
#define SYS_THREAD_CREATE   (SYS_COMOS_BASE + 2)
#define SYS_THREAD_EXIT     (SYS_COMOS_BASE + 3)
#define SYS_THREAD_JOIN     (SYS_COMOS_BASE + 4)
#define SYS_THREAD_DETACH   (SYS_COMOS_BASE + 5)
#define SYS_MUTEX_CREATE    (SYS_COMOS_BASE + 6)
#define SYS_MUTEX_LOCK      (SYS_COMOS_BASE + 7)
#define SYS_MUTEX_UNLOCK    (SYS_COMOS_BASE + 8)
#define SYS_MUTEX_DESTROY   (SYS_COMOS_BASE + 9)
#define SYS_COND_CREATE     (SYS_COMOS_BASE + 10)
#define SYS_COND_WAIT       (SYS_COMOS_BASE + 11)
#define SYS_COND_SIGNAL     (SYS_COMOS_BASE + 12)
#define SYS_COND_BROADCAST  (SYS_COMOS_BASE + 13)
#define SYS_COND_DESTROY    (SYS_COMOS_BASE + 14)
#define SYS_SEM_CREATE      (SYS_COMOS_BASE + 15)
#define SYS_SEM_WAIT        (SYS_COMOS_BASE + 16)
#define SYS_SEM_POST        (SYS_COMOS_BASE + 17)
#define SYS_SEM_DESTROY     (SYS_COMOS_BASE + 18)
#define SYS_SHM_CREATE      (SYS_COMOS_BASE + 19)
#define SYS_SHM_ATTACH      (SYS_COMOS_BASE + 20)
#define SYS_SHM_DETACH      (SYS_COMOS_BASE + 21)
#define SYS_SHM_DESTROY     (SYS_COMOS_BASE + 22)
#define SYS_MSG_CREATE      (SYS_COMOS_BASE + 23)
#define SYS_MSG_SEND        (SYS_COMOS_BASE + 24)
#define SYS_MSG_RECV        (SYS_COMOS_BASE + 25)
#define SYS_MSG_DESTROY     (SYS_COMOS_BASE + 26)
#define SYS_GETINFO         (SYS_COMOS_BASE + 27)
#define SYS_SETINFO         (SYS_COMOS_BASE + 28)
#define SYS_DEBUG           (SYS_COMOS_BASE + 29)

/* ============================================================================
 * Type Definitions
 * ============================================================================ */

/**
 * @brief Syscall handler function type
 */
typedef int64_t (*syscall_handler_t)(uint64_t arg1, uint64_t arg2, 
                                      uint64_t arg3, uint64_t arg4,
                                      uint64_t arg5, uint64_t arg6);

/**
 * @brief Syscall entry in syscall table
 */
typedef struct {
    syscall_handler_t handler;    /* Handler function */
    const char* name;             /* Syscall name */
    int num_args;                 /* Number of arguments */
} syscall_entry_t;

/**
 * @brief Stat structure for file info
 */
typedef struct {
    uint64_t st_dev;        /* Device ID */
    uint64_t st_ino;        /* Inode number */
    uint32_t st_mode;       /* File mode */
    uint32_t st_nlink;      /* Number of links */
    uint32_t st_uid;        /* User ID */
    uint32_t st_gid;        /* Group ID */
    uint64_t st_rdev;       /* Device ID (if special file) */
    int64_t  st_size;       /* File size */
    int64_t  st_blksize;    /* Block size */
    int64_t  st_blocks;     /* Number of blocks */
    uint64_t st_atime;      /* Access time */
    uint64_t st_mtime;      /* Modification time */
    uint64_t st_ctime;      /* Change time */
} stat_t;

/**
 * @brief Timeval structure
 */
typedef struct {
    int64_t tv_sec;     /* Seconds */
    int64_t tv_usec;    /* Microseconds */
} timeval_t;

/**
 * @brief Timespec structure
 */
typedef struct {
    int64_t tv_sec;     /* Seconds */
    int64_t tv_nsec;    /* Nanoseconds */
} timespec_t;

/**
 * @brief Utsname structure (for uname syscall)
 */
typedef struct {
    char sysname[65];   /* System name */
    char nodename[65];  /* Node name */
    char release[65];   /* Release */
    char version[65];   /* Version */
    char machine[65];   /* Machine type */
    char domainname[65]; /* Domain name */
} utsname_t;

/* File mode bits */
#define S_IFMT      0170000     /* File type mask */
#define S_IFSOCK    0140000     /* Socket */
#define S_IFLNK     0120000     /* Symbolic link */
#define S_IFREG     0100000     /* Regular file */
#define S_IFBLK     0060000     /* Block device */
#define S_IFDIR     0040000     /* Directory */
#define S_IFCHR     0020000     /* Character device */
#define S_IFIFO     0010000     /* FIFO */

#define S_ISUID     0004000     /* Set UID bit */
#define S_ISGID     0002000     /* Set GID bit */
#define S_ISVTX     0001000     /* Sticky bit */

#define S_IRWXU     00700       /* Owner: read, write, execute */
#define S_IRUSR     00400       /* Owner: read */
#define S_IWUSR     00200       /* Owner: write */
#define S_IXUSR     00100       /* Owner: execute */

#define S_IRWXG     00070       /* Group: read, write, execute */
#define S_IRGRP     00040       /* Group: read */
#define S_IWGRP     00020       /* Group: write */
#define S_IXGRP     00010       /* Group: execute */

#define S_IRWXO     00007       /* Others: read, write, execute */
#define S_IROTH     00004       /* Others: read */
#define S_IWOTH     00002       /* Others: write */
#define S_IXOTH     00001       /* Others: execute */

/* Open flags */
#define O_RDONLY    0x0000      /* Read only */
#define O_WRONLY    0x0001      /* Write only */
#define O_RDWR      0x0002      /* Read/write */
#define O_CREAT     0x0040      /* Create if not exists */
#define O_EXCL      0x0080      /* Exclusive create */
#define O_NOCTTY    0x0100      /* Not controlling terminal */
#define O_TRUNC     0x0200      /* Truncate */
#define O_APPEND    0x0400      /* Append */
#define O_NONBLOCK  0x0800      /* Non-blocking */
#define O_DSYNC     0x1000      /* Data sync */
#define O_SYNC      0x4000      /* Sync */
#define O_RSYNC     0x8000      /* Read sync */
#define O_DIRECTORY 0x10000     /* Must be directory */
#define O_NOFOLLOW  0x20000     /* Don't follow symlinks */
#define O_CLOEXEC   0x40000     /* Close on exec */

/* Seek offsets */
#define SEEK_SET    0           /* From beginning */
#define SEEK_CUR    1           /* From current position */
#define SEEK_END    2           /* From end */

/* ============================================================================
 * Function Prototypes
 * ============================================================================ */

/**
 * @brief Initialize syscall interface
 */
void syscall_init(void);

/**
 * @brief Register a syscall handler
 * @param number Syscall number
 * @param handler Handler function
 * @param name Syscall name
 * @return 0 on success, -1 on error
 */
int syscall_register(int number, syscall_handler_t handler, const char* name);

/**
 * @brief Unregister a syscall handler
 * @param number Syscall number
 * @return 0 on success, -1 on error
 */
int syscall_unregister(int number);

/**
 * @brief Main syscall dispatcher (called from assembly stub)
 * @param number Syscall number
 * @param arg1-arg6 Syscall arguments
 * @return Syscall return value
 */
int64_t syscall_dispatch(uint64_t number, uint64_t arg1, uint64_t arg2,
                         uint64_t arg3, uint64_t arg4, uint64_t arg5, 
                         uint64_t arg6);

/**
 * @brief Make a syscall from kernel mode (internal use)
 * @param number Syscall number
 * @param ... Arguments
 * @return Syscall result
 */
int64_t syscall_internal(uint64_t number, ...);

#endif /* _COMOS_KERNEL_SYSCALL_H */
