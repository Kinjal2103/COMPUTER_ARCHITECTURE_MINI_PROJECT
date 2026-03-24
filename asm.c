/* Name: Kinjal Agarwal
 * RollNo: 2401CS95
 * Declaration: This submission is my own work.*/

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

#define MAX_SYMBOLS 1024  /* how many labels we can store */
#define MAX_NAME_LEN 64    /* max length of a label name */
#define MAX_LINE_LEN 512  
#define MAX_TOKEN_LEN 128  /* max length of one word (mnemonic/operand) */
#define MAX_PATH_LEN 260  
#define MAX_ERR_SEEN 4096 

#define OP_MIN (-8388608L) /* lowest 24-bit signed value */
#define OP_MAX (8388607L)  /* highest 24-bit signed value */

typedef struct {
    char name[MAX_NAME_LEN]; 
    long value;              /* label value (address or SET value) */
    int line;                
    int is_set;              /* 1 if label came from SET */
    int used;                /* 1 if label is used later (used for warining if not used further)*/
} Symbol;

typedef struct {
    const char *name; 
    int opcode;       
    int has_operand;  /* 1 if this instruction needs an operand */
} Inst;

typedef struct {
    int line;       
    char msg[64];   /* error message text */
} SeenErr;

static Inst g_inst[] = { /* instruction table */
    {"ldc", 0, 1}, {"adc", 1, 1}, {"ldl", 2, 1}, {"stl", 3, 1},
    {"ldnl", 4, 1}, {"stnl", 5, 1}, {"add", 6, 0}, {"sub", 7, 0},
    {"shl", 8, 0}, {"shr", 9, 0}, {"adj", 10, 1}, {"a2sp", 11, 0},
    {"sp2a", 12, 0}, {"call", 13, 1}, {"return", 14, 0}, {"brz", 15, 1},
    {"brlz", 16, 1}, {"br", 17, 1}, {"halt", 18, 0},
    {"data", -1, 1}, {"set", -2, 1},
    {NULL, -99, 0}
};

static Symbol symbols[MAX_SYMBOLS];      /* array which contains all labels */
static int symbol_count = 0;             
static SeenErr seen_errors[MAX_ERR_SEEN];/* array to store all errors */
static int seen_count = 0;               /* how many errors stored */
static int errors = 0;                   /* error counter */
static int warnings = 0;                 
static FILE *log_file = NULL;            /* log file handle */

static void to_lower(char *s)  /* make a word lowercase (HALT -> halt) for easier parsing*/
{
    while (*s != '\0') {
        *s = (char)tolower((unsigned char)*s);
        s++;
    }
}

static void trim(char *s) /* remove extra spaces from both ends of a string */
{
    int n;
    char *p;
    n = (int)strlen(s);
    while (n > 0 && isspace((unsigned char)s[n - 1])) {
        s[n - 1] = '\0';
        n--;
    }
    p = s;
    while (*p != '\0' && isspace((unsigned char)*p)) {
        p++;
    }
    if (p != s) {
        memmove(s, p, strlen(p) + 1);
    }
}

static int valid_label(const char *s) /*To check if it is a vaild label ie contains only letters and digits*/
{
    int i;
    if (s == NULL || s[0] == '\0') return 0;
    if (!isalpha((unsigned char)s[0])) return 0;
    for (i = 1; s[i] != '\0'; i++) {
        if (!isalnum((unsigned char)s[i])) return 0;
    }
    return 1;
}

static int find_symbol(const char *name) /* find label in symbol table */
{
    int i;
    for (i = 0; i < symbol_count; i++) {
        if (strcmp(symbols[i].name, name) == 0) return i;
    }
    return -1;
}

static int add_symbol(const char *name, long value, int line, int is_set) /* add label into symbol table */
{
    if (symbol_count >= MAX_SYMBOLS) return 0;
    strncpy(symbols[symbol_count].name, name, MAX_NAME_LEN - 1);
    symbols[symbol_count].name[MAX_NAME_LEN - 1] = '\0';
    symbols[symbol_count].value = value;
    symbols[symbol_count].line = line;
    symbols[symbol_count].is_set = is_set;
    symbols[symbol_count].used = 0;
    symbol_count++;
    return 1;
}

static int find_inst(const char *m) /* find instruction in the table */
{
    int i = 0;
    while (g_inst[i].name != NULL) {
        if (strcmp(g_inst[i].name, m) == 0) return i;
        i++;
    }
    return -1;
}

static int is_branch(const char *m)  /*to check if branch or call as they need PC-relative offset */
{
    return strcmp(m, "br") == 0 || strcmp(m, "brz") == 0 ||
           strcmp(m, "brlz") == 0 || strcmp(m, "call") == 0;
}

static int parse_num(const char *tok, long *out) /* parse decimal/hex/octal number */
{
    char *endp;
    long v;
    if (tok == NULL || tok[0] == '\0') return 0;
    v = strtol(tok, &endp, 0); /*strtol converts string to long integer Syntax : long strtol(const char *str, char **endptr, int base);*/
    if (*endp != '\0') return 0;
    *out = v;
    return 1;
}

static int seen_error(int line, const char *msg)  /* avoid printing same error twice */
{
    int i;
    for (i = 0; i < seen_count; i++) {
        if (seen_errors[i].line == line && strcmp(seen_errors[i].msg, msg) == 0) return 1;
    }
    return 0;
}

static void remember_error(int line, const char *msg) /* store error so we can skip duplicates */
{
    if (seen_count >= MAX_ERR_SEEN) return;
    seen_errors[seen_count].line = line;
    strncpy(seen_errors[seen_count].msg, msg, 63);
    seen_errors[seen_count].msg[63] = '\0';
    seen_count++;
}

static void log_info(const char *msg) /* print info to console and log file */
{
    printf("%s\n", msg);
    if (log_file != NULL) fprintf(log_file, "%s\n", msg);
}

static void error_at(int line, const char *msg, const char *src) /* print error with the original line text */
{
    if (seen_error(line, msg)) return;
    remember_error(line, msg);
    printf("Error (line %d): %s\n", line, msg);
    printf("   -> %s\n", src);
    if (log_file != NULL) {
        fprintf(log_file, "Error (line %d): %s\n", line, msg);
        fprintf(log_file, "   -> %s\n", src);
    }
    errors++;
}

static void warning_at(int line, const char *msg)
{
    if (line > 0) {
        printf("Warning (line %d): %s\n", line, msg);
        if (log_file != NULL) fprintf(log_file, "Warning (line %d): %s\n", line, msg);
    } else {
        printf("Warning: %s\n", msg);
        if (log_file != NULL) fprintf(log_file, "Warning: %s\n", msg);
    }
    warnings++;
}

static int read_line(FILE *fp, char *out) /* read one line, remove comment after ';', trim spaces */
{
    char raw[MAX_LINE_LEN];
    char *semi;     /*Pointer to semicolon position*/
    if (fgets(raw, sizeof(raw), fp) == NULL) return 0;
    raw[sizeof(raw) - 1] = '\0';
    raw[strcspn(raw, "\r\n")] = '\0';  /*Remove newline characters*/
    semi = strchr(raw, ';');
    if (semi != NULL) *semi = '\0';
    strncpy(out, raw, MAX_LINE_LEN - 1);
    out[MAX_LINE_LEN - 1] = '\0';
    trim(out);
    return 1;
}

static int split_label_stmt(const char *line, char *label, char *stmt) /* split "label" and "instruction" into two parts */
{
    const char *c;
    int n;
    c = strchr(line, ':');
    if (c == NULL) {
        label[0] = '\0';
        strncpy(stmt, line, MAX_LINE_LEN - 1);
        stmt[MAX_LINE_LEN - 1] = '\0';
        trim(stmt);
        return 0;
    }
    n = (int)(c - line);
    if (n >= MAX_NAME_LEN) n = MAX_NAME_LEN - 1;
    strncpy(label, line, (size_t)n);
    label[n] = '\0';
    trim(label);
    strncpy(stmt, c + 1, MAX_LINE_LEN - 1);
    stmt[MAX_LINE_LEN - 1] = '\0';
    trim(stmt);
    return 1;
}

static int parse_stmt(const char *stmt, char *m, char *op, int *extra) /* split statement into mnemonic + operand */
{
    const char *p;
    int i;

    m[0] = '\0';
    op[0] = '\0';
    *extra = 0;

    p = stmt;
    while (*p != '\0' && isspace((unsigned char)*p)) p++;
    if (*p == '\0') return 0;

    i = 0;
    while (*p != '\0' && !isspace((unsigned char)*p)) {
        if (i < MAX_TOKEN_LEN - 1) m[i++] = *p;
        p++;
    }
    m[i] = '\0';
    to_lower(m);

    while (*p != '\0' && isspace((unsigned char)*p)) p++;
    if (*p == '\0') return 1;

    i = 0;
    while (*p != '\0' && !isspace((unsigned char)*p)) {
        if (i < MAX_TOKEN_LEN - 1) op[i++] = *p;
        p++;
    }
    op[i] = '\0';

    while (*p != '\0' && isspace((unsigned char)*p)) p++;
    if (*p != '\0') *extra = 1;

    return 1;
}

static unsigned int encode(long operand, int opcode)
{
    unsigned int op24 = (unsigned int)(operand & 0x00FFFFFFL);
    return (op24 << 8) | (unsigned int)(opcode & 0xFF);
}

static void make_out_name(const char *in, const char *ext, char *out) /* build output file name: test.asm -> test.o/.lst/.log */
{
    const char *start; /*Start of Filename*/
    const char *dot;   /*position of file extension*/
    const char *s1;
    const char *s2;
    size_t n;

    s1 = strrchr(in, '/');
    s2 = strrchr(in, '\\');
    start = in;
    if (s1 != NULL && s2 != NULL) start = (s1 > s2) ? s1 + 1 : s2 + 1;
    else if (s1 != NULL) start = s1 + 1;
    else if (s2 != NULL) start = s2 + 1;

    dot = strrchr(start, '.');
    if (dot == NULL) dot = start + strlen(start);

    n = (size_t)(dot - start);
    if (n + strlen(ext) + 1 > MAX_PATH_LEN) n = MAX_PATH_LEN - strlen(ext) - 1;

    strncpy(out, start, n);
    out[n] = '\0';
    strncat(out, ext, MAX_PATH_LEN - strlen(out) - 1);
}

static int process(FILE *fp, int pass, FILE *obj, FILE *lst)
{
    char line[MAX_LINE_LEN];
    char label[MAX_NAME_LEN];
    char stmt[MAX_LINE_LEN];
    char m[MAX_TOKEN_LEN];
    char op[MAX_TOKEN_LEN];

    int line_no = 0; /* current line number */
    long pc = 0;     /* address counter */
    int has_label;
    int has_extra;
    int idx;
    int symi;
    int has_halt = 0;
    long n;
    long operand;
    long setv;
    unsigned int word;

    while (read_line(fp, line)) { /* read each input line */
        line_no++;
        if (line[0] == '\0') continue;

        has_label = split_label_stmt(line, label, stmt);

        if (has_label) { /* handle labels */
            if (!valid_label(label)) {
                error_at(line_no, "Invalid label name", line);
                continue;
            }
            if (pass == 1) {
                if (find_symbol(label) != -1) {
                    error_at(line_no, "Duplicate label", line);
                    continue;
                }
            } else {
                if (stmt[0] == '\0') {
                    fprintf(lst, "%08lX          %s:\n", pc, label);
                    continue;
                }
            }
        }

        if (stmt[0] == '\0') { /* label-only line */
            if (pass == 1 && has_label) {
                if (!add_symbol(label, pc, line_no, 0)) {
                    error_at(line_no, "Symbol table overflow", line);
                }
            }
            continue;
        }

        if (!parse_stmt(stmt, m, op, &has_extra)) { /* bad syntax */
            error_at(line_no, "Invalid statement", line);
            continue;
        }

        if (strcmp(m, "set") == 0) { /* SET pseudo-op */
            if (!has_label) {
                error_at(line_no, "SET must be used with a label", line);
                continue;
            }
            if (has_extra) {
                error_at(line_no, "Extra text at end of line", line);
                continue;
            }
            if (!parse_num(op, &setv)) {
                error_at(line_no, "Invalid number for SET", line);
                continue;
            }
            if (pass == 1) {
                if (!add_symbol(label, setv, line_no, 1)) {
                    error_at(line_no, "Symbol table overflow", line);
                }
            }
            continue;
        }

        if (pass == 1 && has_label) {
            if (!add_symbol(label, pc, line_no, 0)) {
                error_at(line_no, "Symbol table overflow", line);
                continue;
            }
        }

        if (pass == 1) { /* pass 1 only counts addresses */
            if (find_inst(m) != -1) pc++;
            continue;
        }

        if (has_extra) {
            error_at(line_no, "Extra text at end of line", line);
            continue;
        }

        idx = find_inst(m); /* pass 2 needs real instruction */
        if (idx == -1) {
            error_at(line_no, "Unknown instruction", line);
            continue;
        }

        if (g_inst[idx].has_operand) { /* instruction with operand */
            if (op[0] == '\0') {
                error_at(line_no, "Missing operand", line);
                continue;
            }

            if (parse_num(op, &n)) { /* numeric operand */
                operand = n;
            } else {
                /* label operand */
                if (!valid_label(op)) {
                    error_at(line_no, "Invalid operand", line);
                    continue;
                }
                symi = find_symbol(op);
                if (symi == -1) {
                    error_at(line_no, "Undefined label", line);
                    continue;
                }
                symbols[symi].used = 1;
                if (is_branch(m)) operand = symbols[symi].value - (pc + 1);
                else operand = symbols[symi].value;
            }

            if (strcmp(m, "data") == 0) { /* raw data */
                word = (unsigned int)operand;
            } else {
                /* normal instruction encoding */
                if (operand < OP_MIN || operand > OP_MAX) {
                    error_at(line_no, "Operand out of 24-bit signed range", line);
                    continue;
                }
                word = encode(operand, g_inst[idx].opcode);
            }

            fwrite(&word, sizeof(word), 1, obj);
            if (has_label) fprintf(lst, "%08lX          %s:\n", pc, label);
            fprintf(lst, "%08lX %08X %s %s\n", pc, word, m, op);
            pc++;
            continue;
        }

        if (op[0] != '\0') { /* no-operand instruction got extra operand */
            error_at(line_no, "Unexpected operand", line);
            continue;
        }

        word = encode(0, g_inst[idx].opcode);
        fwrite(&word, sizeof(word), 1, obj);
        if (has_label) fprintf(lst, "%08lX          %s:\n", pc, label);
        fprintf(lst, "%08lX %08X %s\n", pc, word, m);

        if (strcmp(m, "halt") == 0) has_halt = 1;
        pc++;
    }

    if (pass == 2 && !has_halt) warning_at(0, "No HALT instruction found");
    return errors == 0;
}

static void warn_unused_labels(void) /*print warnings*/
{
    int i;
    for (i = 0; i < symbol_count; i++) {
        if (!symbols[i].is_set && !symbols[i].used) {
            warning_at(symbols[i].line, "Label defined but never used");
        }
    }
}

int main(int argc, char *argv[])
{
    FILE *fp;
    FILE *obj;
    FILE *lst;
    char oname[MAX_PATH_LEN];
    char lname[MAX_PATH_LEN];
    char gname[MAX_PATH_LEN];
    int ok;

    if (sizeof(unsigned int) != 4U) { /* 32-bit word check */
        printf("Error: requires 32-bit unsigned int.\n");
        return 1;
    }
    if (argc < 2) {
        printf("Usage: asm <inputfile>\n");
        return 1;
    }

    make_out_name(argv[1], ".o", oname);
    make_out_name(argv[1], ".lst", lname);
    make_out_name(argv[1], ".log", gname);

    log_file = fopen(gname, "w");
    if (log_file == NULL) {
        printf("Cannot create log file %s\n", gname);
        return 1;
    }

    fp = fopen(argv[1], "r");
    if (fp == NULL) {
        printf("Cannot open source file %s\n", argv[1]);
        fclose(log_file);
        return 1;
    }
    process(fp, 1, NULL, NULL);
    fclose(fp);

    fp = fopen(argv[1], "r");
    if (fp == NULL) {
        printf("Cannot reopen source file %s\n", argv[1]);
        fclose(log_file);
        return 1;
    }

    obj = fopen(oname, "wb");
    lst = fopen(lname, "w");
    if (obj == NULL || lst == NULL) {
        printf("Cannot create output files\n");
        if (obj != NULL) fclose(obj);
        if (lst != NULL) fclose(lst);
        fclose(fp);
        fclose(log_file);
        return 1;
    }

    ok = process(fp, 2, obj, lst);

    fclose(obj);
    fclose(lst);
    fclose(fp);
    warn_unused_labels();

    if (!ok || errors > 0) {
        remove(oname);
        remove(lname);
        printf("Assembly failed with %d errors. See %s\n", errors, gname);
        if (log_file != NULL) fprintf(log_file, "Assembly failed with %d errors.\n", errors);
        fclose(log_file);
        return 1;
    }
    {
        char buf[320];
        sprintf(buf, "Assembly successful with %d warning(s).", warnings);
        log_info(buf);
        sprintf(buf, "Object: %s", oname);
        log_info(buf);
        sprintf(buf, "Listing: %s", lname);
        log_info(buf);
        sprintf(buf, "Log: %s", gname);
        log_info(buf);
    }
    fclose(log_file);
    return 0;
}