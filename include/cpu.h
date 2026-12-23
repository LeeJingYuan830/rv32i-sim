#ifndef CPU_H
#define CPU_H

#include <stdint.h>
#include <stdbool.h>

#define DRAM_BASE 0x80000000
#define MEM_SIZE  (128 * 1024 * 1024) // 128MB, fully sufficient for compliance tests

// Machine-mode CSR addresses (minimal privileged subset)
#define CSR_MSTATUS 0x300
#define CSR_MTVEC   0x305
#define CSR_MEPC    0x341
#define CSR_MCAUSE  0x342

// Exception cause codes
#define CAUSE_ECALL_M 11

typedef struct {
    uint32_t regs[32];
    uint32_t pc;
    uint8_t *mem;           // Dynamically allocated to keep stack footprint clean
    bool halted;
    bool fault;             // True if execution halted due to an error or fault
    uint32_t tohost_addr;   // Target address for test result reporting
    uint32_t test_result;   // Stores exit code reported to tohost

    // Machine-mode CSRs
    uint32_t mstatus;
    uint32_t mtvec;
    uint32_t mepc;
    uint32_t mcause;
} CPU;

bool cpu_init(CPU *cpu);
void cpu_free(CPU *cpu);
uint32_t cpu_fetch(CPU *cpu);
void cpu_step(CPU *cpu);

#endif /* CPU_H */