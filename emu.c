/* Name: Kinjal Agarwal
 * RollNo: 2401CS95
 * Declaration: This submission is my own work.*/

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdarg.h>

#define MEMORY_SIZE 10000
#define MAX_PATH_LEN 260

int memory[MEMORY_SIZE]; /* main memory for emulator */
static FILE *log_file = NULL; 

static const char *inst_name[] = {
"ldc","adc","ldl","stl","ldnl","stnl",
"add","sub","shl","shr","adj",
"a2sp","sp2a","call","return",
"brz","brlz","br","halt"
};

static void build_log_name(const char *obj_path, char *out) /* build <object>.log from input file name */
{
    const char *start;
    const char *dot;
    const char *s1;
    const char *s2;
    size_t base_len;

    s1 = strrchr(obj_path, '/');
    s2 = strrchr(obj_path, '\\');
    start = obj_path;
    if (s1 != NULL && s2 != NULL) {
        start = (s1 > s2) ? s1 + 1 : s2 + 1;
    } else if (s1 != NULL) {
        start = s1 + 1;
    } else if (s2 != NULL) {
        start = s2 + 1;
    }

    dot = strrchr(start, '.');
    if (dot == NULL) {
        dot = start + strlen(start);
    }

    base_len = (size_t)(dot - start);
    if (base_len > MAX_PATH_LEN - 5) {
        base_len = MAX_PATH_LEN - 5;
    }
    strncpy(out, start, base_len);
    out[base_len] = '\0';
    strcat(out, ".log");
}

static void log_printf(const char *fmt, ...)
{
    va_list ap; /*to handle variable arguments*/
    va_start(ap, fmt);
    vprintf(fmt, ap);
    va_end(ap);

    if (log_file != NULL) {
        va_start(ap, fmt);
        vfprintf(log_file, fmt, ap);
        va_end(ap);
    }
}

static int check_addr(int idx, const char *opname) /* bounds check for memory access */
{
    if (idx < 0 || idx >= MEMORY_SIZE)
    {
        log_printf("Memory out of bounds in %s: %d\n", opname, idx);
        return 0;
    }
    return 1;
}

static void print_mem_window(int center, int radius) /* show memory values around an address */
{
    int start;
    int end;
    int i;

    start = center - radius;
    if (start < 0) {
        start = 0;
    }

    end = center + radius;
    if (end >= MEMORY_SIZE) {
        end = MEMORY_SIZE - 1;
    }

    log_printf("   memory window ");
    for (i = start; i <= end; i++) {
        log_printf("M[%d]=%d", i, memory[i]);
        if (i < end) {
            log_printf(", ");
        }
    }
    log_printf("\n");
}
/* dump a memory range in hex (address + value) */
static void dump_mem_range(int start, int end)
{
    int i;
    int s;
    int e;

    s = start;
    e = end;
    if (s < 0) {
        s = 0;
    }
    if (e >= MEMORY_SIZE) {
        e = MEMORY_SIZE - 1;
    }
    if (s > e) {
        return;
    }

    log_printf("Memory dump [%d..%d]\n", s, e);
    for (i = s; i <= e; i++) {
        if ((i - s) % 4 == 0) {
            log_printf("%08d", i);
        }
        log_printf(" %08X", (unsigned int)memory[i]);
        if ((i - s) % 4 == 3 || i == e) {
            log_printf("\n");
        }
    }
}

int main(int argc, char *argv[])
{
    FILE *fp;
    int A = 0, B = 0, PC = 0, SP = 0;
    int instruction, opcode, operand;
    int program_size;
    int addr;
    char log_name[MAX_PATH_LEN];
    int dump_end;
    int dump_extra;

    /* need one object file argument */
    if (argc < 2)
    {
        log_printf("Usage: emu <objectfile>\n");
        return 1;
    }

    build_log_name(argv[1], log_name);
    log_file = fopen(log_name, "a");

    /* load object file into memory */
    fp = fopen(argv[1], "rb");
    if (fp == NULL)
    {
        log_printf("Cannot open object file\n");
        if (log_file != NULL) {
            fclose(log_file);
            log_file = NULL;
        }
        return 1;
    }

    program_size = fread(memory, sizeof(int), MEMORY_SIZE, fp);
    fclose(fp);

    while (1)
    {
        /* stop if PC goes outside loaded program */
        if (PC < 0 || PC >= program_size)
        {
            log_printf("PC out of bounds: %d\n", PC);
            if (log_file != NULL) {
                fclose(log_file);
                log_file = NULL;
            }
            return 1;
        }
        instruction = memory[PC];

        /* decode */
        opcode = instruction & 0xFF;
        operand = instruction >> 8;
        if (opcode < 0 || opcode > 18)
        {
            log_printf("Unknown opcode %d at PC=%d\n", opcode, PC);
            if (log_file != NULL) {
                fclose(log_file);
                log_file = NULL;
            }
            return 1;
        }

        log_printf("PC=%04d  %-6s %6d   A=%6d  B=%6d  SP=%6d\n",
            PC, inst_name[opcode], operand, A, B, SP);

        PC++;

        switch (opcode)
        {
            case 0: /* ldc */
                B = A;
                A = operand;
                break;

            case 1: /* adc */
                A = A + operand;
                break;

            case 2: /* ldl */
                B = A;
                addr = SP + operand;
                if (!check_addr(addr, "ldl"))
                    return 1;
                log_printf("   load memory[%d]\n", addr);
                print_mem_window(addr, 3);
                A = memory[addr];
                break;

            case 3: /* stl */
                addr = SP + operand;
                if (!check_addr(addr, "stl"))
                    return 1;
                log_printf("   store memory[%d] = %d\n", addr, A);
                memory[addr] = A;
                print_mem_window(addr, 3);
                A = B;
                break;

            case 4: /* ldnl */
                addr = A + operand;
                if (!check_addr(addr, "ldnl"))
                    return 1;
                log_printf("   load memory[%d]\n", addr);
                print_mem_window(addr, 3);
                A = memory[addr];
                break;

            case 5: /* stnl */
                addr = A + operand;
                if (!check_addr(addr, "stnl"))
                    return 1;
                log_printf("WRITE MEM[%d] = %d\n", addr, B);
                memory[addr] = B;
                print_mem_window(addr, 3);
                break;
            case 6: /* add */
                A = B + A;
                break;

            case 7: /* sub */
                A = B - A;
                break;
            case 8: /* shl */
                A = B << A;
                break;

            case 9: /* shr */
                A = B >> A;
                break;

            case 10: /* adj */
                SP = SP + operand;
                break;

            case 11: /* a2sp */
                SP = A;
                A = B;
                break;

            case 12: /* sp2a */
                B = A;
                A = SP;
                break;

            case 13: /* call */
                B = A;
                A = PC;
                PC = PC + operand;
                continue;

            case 14: /* return */
                PC = A;
                A = B;
                continue;

            case 15: /* brz */
                if (A == 0)
                    PC = PC + operand;
                break;

            case 16: /* brlz */
                if (A < 0)
                    PC = PC + operand;
                break;
            case 17: /* br */
                PC = PC + operand;
                break;

            case 18: /* HALT */
                log_printf("HALT reached\n");
                dump_extra = 16;
                dump_end = program_size - 1 + dump_extra;
                dump_mem_range(0, dump_end);

                if (log_file != NULL) {
                    fclose(log_file);
                    log_file = NULL;
                }
                return 0;

            default:
                log_printf("Unknown opcode %d\n", opcode);
                if (log_file != NULL) {
                    fclose(log_file);
                    log_file = NULL;
                }
                return 1;
        }
    }
}
