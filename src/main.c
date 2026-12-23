#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <stdint.h>
#include "cpu.h"
#include "elf_loader.h"

static bool is_elf_file(const char *filename) {
    FILE *fp = fopen(filename, "rb");
    if (!fp) {
        return false;
    }
    uint8_t magic[4] = {0};
    bool match = (fread(magic, 1, 4, fp) == 4 &&
                  magic[0] == 0x7F && magic[1] == 'E' &&
                  magic[2] == 'L'  && magic[3] == 'F');
    fclose(fp);
    return match;
}

int main(int argc, char *argv[]) {
    if (argc < 2) {
        printf("Usage: %s <program.bin | program.elf>\n", argv[0]);
        return 1;
    }

    CPU cpu;
    if (!cpu_init(&cpu)) {
        return 1;
    }

    const char *filename = argv[1];
    ELFInfo elf_info = {0, 0};

    if (is_elf_file(filename)) {
        if (!load_elf(filename, &cpu, &elf_info)) {
            printf("[ERROR] Failed to load ELF image: %s\n", filename);
            cpu_free(&cpu);
            return 1;
        }
        cpu.pc = elf_info.entry;
        cpu.tohost_addr = elf_info.tohost_addr;
    } else {
        // Fallback: Raw binary loader (loaded at offset 0x00000000)
        FILE *fp = fopen(filename, "rb");
        if (!fp) {
            printf("[ERROR] Cannot open file: %s\n", filename);
            cpu_free(&cpu);
            return 1;
        }
        size_t bytes_read = fread(cpu.mem, 1, MEM_SIZE, fp);
        fclose(fp);
        cpu.pc = 0;
        printf("[INFO] Loaded %zu raw bytes from %s into RAM.\n", bytes_read, filename);
    }

    while (!cpu.halted) {
        cpu_step(&cpu);
    }

    int exit_status = 0;
    if (cpu.fault) {
        printf("[FAIL] %s (Execution halted due to fault at PC 0x%08X)\n", filename, cpu.pc);
        exit_status = 1;
    } else if (cpu.tohost_addr != 0) {
        if (cpu.test_result == 1) {
            printf("[PASS] %s\n", filename);
            exit_status = 0;
        } else {
            uint32_t failed_subtest = cpu.test_result >> 1;
            printf("[FAIL] %s (Failed at test case #%u, code: 0x%X)\n",
                   filename, failed_subtest, cpu.test_result);
            exit_status = 1;
        }
    } else {
        exit_status = (cpu.regs[10] == 0) ? 0 : 1;
    }

    cpu_free(&cpu);
    return exit_status;
}