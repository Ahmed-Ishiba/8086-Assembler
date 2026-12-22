#include <stdio.h>
#include <string.h>
#include <ctype.h>
#include <stdlib.h>

#define MAX_TOKEN_LENGTH 16
#define MAX_INSTRUCTIONS 50

// ADD/OR/ADC/SBB/AND/SUB/XOR/CMP: 
#define ALU(n, base, ext) \
    {n, OP_AL,  OP_IMM8,  (base) + 4, ENC_ACC_IMM,   -1},  \
    {n, OP_AX,  OP_IMM16, (base) + 5, ENC_ACC_IMM,   -1},  \
    {n, OP_RM8,  OP_IMM8,  0x80,      ENC_MODRM_EXT, ext}, \
    {n, OP_RM16, OP_IMM16, 0x81,      ENC_MODRM_EXT, ext}, \
    {n, OP_RM8,  OP_R8,    (base),     ENC_MODRM,    -1},  \
    {n, OP_RM16, OP_R16,   (base) + 1, ENC_MODRM,    -1},  \
    {n, OP_R8,   OP_RM8,   (base) + 2, ENC_MODRM,    -1},  \
    {n, OP_R16,  OP_RM16,  (base) + 3, ENC_MODRM,    -1}

// NOT/MUL/IMUL/DIV/IDIV
#define UNARY(n, ext) \
    {n, OP_RM8,  OP_NONE, 0xF6, ENC_MODRM_EXT, ext}, \
    {n, OP_RM16, OP_NONE, 0xF7, ENC_MODRM_EXT, ext}


// Shifts/rotates: count is either the number 1 or CL. Differ only in /digit.
#define SHIFT(n, ext) \
    {n, OP_RM8,  OP_ONE, 0xD0, ENC_MODRM_EXT, ext}, \
    {n, OP_RM16, OP_ONE, 0xD1, ENC_MODRM_EXT, ext}, \
    {n, OP_RM8,  OP_CL,  0xD2, ENC_MODRM_EXT, ext}, \
    {n, OP_RM16, OP_CL,  0xD3, ENC_MODRM_EXT, ext}
    

typedef enum {
    REGISTER,
    SEGMENT,
    IMMEDIATE,
    MEMORY,
    NULL_OPERAND,
} OperandType;
typedef enum {
    OP_NONE,
    OP_R8,
    OP_R16,
    OP_RM8,
    OP_RM16,
    OP_SREG,
    OP_IMM8,
    OP_IMM16,
    OP_AL,
    OP_AX,
    OP_CL,     
    OP_ONE,
    OP_SREGW 
} OperandPattern;
typedef enum {
    ENC_MODRM,
    ENC_MODRM_EXT,
    ENC_OPCODE_REG,
    ENC_FIXED,
    ENC_ACC_IMM,
    ENC_OPCODE_REG2,
    ENC_OPCODE_SREG
} EncodingType;
typedef enum {
    AL = 0,
    CL = 1,
    DL = 2,
    BL = 3,
    AH = 4,
    CH = 5,
    DH = 6,
    BH = 7,
    AX = 8,
    CX = 9,
    DX = 10,
    BX = 11,
    SP = 12,
    BP = 13,
    SI = 14,
    DI = 15,
    CS = 16,
    DS = 17,
    SS = 18,
    ES = 19,
    NONE = -1
} Register;

typedef struct {
    const char* mnemonic;
    OperandPattern dst;
    OperandPattern src;
    unsigned char opcode;
    EncodingType encoding;
    int modrm_ext;
} InstructionForm;

typedef struct {
    OperandType type;
    Register reg;
    int value;
    int size;       // 8 or 16 bits
} Operand;

typedef struct {
    char mnemonic[MAX_TOKEN_LENGTH];    
    Operand operand1;
    Operand operand2;
}instruction;

InstructionForm instruction_table[] = {
    // MOV r/m8, r8
    {"MOV", OP_RM8, OP_R8, 0x88, ENC_MODRM, -1},
    // MOV r/m16, r16
    {"MOV", OP_RM16, OP_R16, 0x89, ENC_MODRM, -1},
    // MOV r8, r/m8
    {"MOV", OP_R8, OP_RM8, 0x8A, ENC_MODRM, -1},
    // MOV r16, r/m16
    {"MOV", OP_R16, OP_RM16, 0x8B, ENC_MODRM, -1},
    // MOV r/m8, imm8
    {"MOV", OP_RM8, OP_IMM8, 0xC6, ENC_MODRM_EXT, 0},
    // MOV r16, imm16
    {"MOV", OP_R16, OP_IMM16, 0xB8, ENC_OPCODE_REG, -1},
    // MOV r/m16, imm16
    {"MOV", OP_RM16, OP_IMM16, 0xC7, ENC_MODRM_EXT, 0},
    // MOV r8, imm8
    {"MOV", OP_R8, OP_IMM8, 0xB0, ENC_OPCODE_REG, -1},

    {"HLT",  OP_NONE, OP_NONE, 0xF4, ENC_FIXED, -1},
    {"NOP",  OP_NONE, OP_NONE, 0x90, ENC_FIXED, -1},
    {"CLC",  OP_NONE, OP_NONE, 0xF8, ENC_FIXED, -1},
    {"STC",  OP_NONE, OP_NONE, 0xF9, ENC_FIXED, -1},
    {"CMC",  OP_NONE, OP_NONE, 0xF5, ENC_FIXED, -1},
    {"CLD",  OP_NONE, OP_NONE, 0xFC, ENC_FIXED, -1},
    {"STD",  OP_NONE, OP_NONE, 0xFD, ENC_FIXED, -1},
    {"CLI",  OP_NONE, OP_NONE, 0xFA, ENC_FIXED, -1},
    {"STI",  OP_NONE, OP_NONE, 0xFB, ENC_FIXED, -1},
    {"WAIT", OP_NONE, OP_NONE, 0x9B, ENC_FIXED, -1},
    {"RET",  OP_NONE, OP_NONE, 0xC3, ENC_FIXED, -1},
    {"IRET", OP_NONE, OP_NONE, 0xCF, ENC_FIXED, -1},
    {"MOVSB", OP_NONE, OP_NONE, 0xA4, ENC_FIXED, -1},
    {"MOVSW", OP_NONE, OP_NONE, 0xA5, ENC_FIXED, -1},
    {"CMPSB", OP_NONE, OP_NONE, 0xA6, ENC_FIXED, -1},
    {"CMPSW", OP_NONE, OP_NONE, 0xA7, ENC_FIXED, -1},
    {"SCASB", OP_NONE, OP_NONE, 0xAE, ENC_FIXED, -1},
    {"SCASW", OP_NONE, OP_NONE, 0xAF, ENC_FIXED, -1},
    {"LODSB", OP_NONE, OP_NONE, 0xAC, ENC_FIXED, -1},
    {"LODSW", OP_NONE, OP_NONE, 0xAD, ENC_FIXED, -1},

    // two-operand ALU family
    ALU("ADD", 0x00, 0),
    ALU("OR",  0x08, 1),
    ALU("ADC", 0x10, 2),
    ALU("SBB", 0x18, 3),
    ALU("AND", 0x20, 4),
    ALU("SUB", 0x28, 5),
    ALU("XOR", 0x30, 6),
    ALU("CMP", 0x38, 7),

    // INC/DEC: the 16-bit register row must come before the r/m16 row
    {"INC", OP_R16,  OP_NONE, 0x40, ENC_OPCODE_REG, -1},
    {"INC", OP_RM8,  OP_NONE, 0xFE, ENC_MODRM_EXT,   0},
    {"INC", OP_RM16, OP_NONE, 0xFF, ENC_MODRM_EXT,   0},
    {"DEC", OP_R16,  OP_NONE, 0x48, ENC_OPCODE_REG, -1},
    {"DEC", OP_RM8,  OP_NONE, 0xFE, ENC_MODRM_EXT,   1},
    {"DEC", OP_RM16, OP_NONE, 0xFF, ENC_MODRM_EXT,   1},

    UNARY("NOT", 2),
    UNARY("MUL", 4),
    UNARY("IMUL", 5),
    UNARY("DIV", 6),
    UNARY("IDIV", 7),
    // PUSH / POP
    {"PUSH", OP_R16,   OP_NONE, 0x50, ENC_OPCODE_REG,  -1},
    {"PUSH", OP_SREG,  OP_NONE, 0x06, ENC_OPCODE_SREG, -1},
    {"POP",  OP_R16,   OP_NONE, 0x58, ENC_OPCODE_REG,  -1},
    {"POP",  OP_SREGW, OP_NONE, 0x07, ENC_OPCODE_SREG, -1},

    // shifts and rotates
    SHIFT("ROL", 0), SHIFT("ROR", 1), SHIFT("RCL", 2), SHIFT("RCR", 3),
    SHIFT("SHL", 4), SHIFT("SAL", 4), SHIFT("SHR", 5), SHIFT("SAR", 7),

    // XCHG: the accumulator forms are the short 1-byte ones, so they go first
    {"XCHG", OP_AX,   OP_R16, 0x90, ENC_OPCODE_REG2, -1},
    {"XCHG", OP_R16,  OP_AX,  0x90, ENC_OPCODE_REG,  -1},
    {"XCHG", OP_RM8,  OP_R8,  0x86, ENC_MODRM,       -1},
    {"XCHG", OP_RM16, OP_R16, 0x87, ENC_MODRM,       -1},
    
};

/*
instrutions
MOV, XCHG, PUSH, POP, LEA

ADD, SUB, ADC,SBB,INC, DEC, MUL, IMUL, DIV, IDIV

AND, OR, XOR, NOT, TEST, SHL, SHR, SAL, SAR, ROL, ROR, RCL, RCR

JMP, JC, JNC, JZ,JNZ, JS, JNS, JO, JNO, CAL, RET, INT, IRET

MOVSB, MOVSW, CMPSB, CMPSW, SCASB, SCASW, LODSB, LODSW

IN, OUT

CLC, STC, CMC, CLD, STD, CLI, STI, HLT

NOP, WAIT ESC
*/
int matches(Operand op, OperandPattern pattern) {
    switch (pattern) {
        case OP_NONE:
            return op.type == NULL_OPERAND;
        case OP_R8:
            return op.type == REGISTER && op.size == 8;
        case OP_R16:
            return op.type == REGISTER && op.size == 16;
        case OP_RM8:
            return (op.type == REGISTER || op.type == MEMORY)&& op.size == 8;
        case OP_RM16:
            return (op.type == REGISTER || op.type == MEMORY)&& op.size == 16;
        case OP_SREG:
            return op.type == SEGMENT;
        case OP_IMM8:
            return op.type == IMMEDIATE &&op.value >= -128 && op.value <= 255;
        case OP_IMM16:
            return op.type == IMMEDIATE &&op.value >= -32768 && op.value <= 65535;
        case OP_AL:
            return op.type == REGISTER && op.reg == AL;
        case OP_AX:
            return op.type == REGISTER && op.reg == AX;

        case OP_CL:
            return op.type == REGISTER && op.reg == CL;
        case OP_ONE:
            return op.type == IMMEDIATE && op.value == 1;
        case OP_SREGW:
            return op.type == SEGMENT && op.reg != CS;
        default:
            return 0;
    }
}
const InstructionForm* findInstructionForm(instruction inst) {

    int table_size = sizeof(instruction_table) /sizeof(instruction_table[0]);
    for (int i = 0; i < table_size; i++) {
        InstructionForm* form = &instruction_table[i];
        if (strcmp(inst.mnemonic, form->mnemonic) != 0)continue;
        if (!matches(inst.operand1, form->dst))continue;
        if (!matches(inst.operand2, form->src))continue;
        return form;
    }
    return NULL;
}
/*
typedef enum {
    OP_NONE,
    OP_R8,
    OP_R16,
    OP_RM8,
    OP_RM16,
    OP_SREG,
    OP_IMM8,
    OP_IMM16
} OperandPattern;
*/
int getSegCode(Register reg) {
    switch (reg) {
        case ES: return 0;
        case CS: return 1;
        case SS: return 2;
        case DS: return 3;
        default: return -1;
    }
}
int getRegisterCode(Register reg) {
    if (reg >= AL && reg <= BH)return reg;
    if (reg >= AX && reg <= DI)return reg - AX;
    return -1;
}

int calcModRM(const InstructionForm* form, const instruction* instr) {
    int mod = 3;
    int reg = -1,rm=-1;
    Operand dst = instr->operand1;
    Operand src = instr->operand2;

    if(form->encoding == ENC_MODRM_EXT){
        reg = form->modrm_ext;
        if (dst.type != REGISTER)return -1;
        rm = getRegisterCode(dst.reg);
    }
    else if(form->encoding == ENC_MODRM){
        if(form->dst == OP_RM8 || form->dst == OP_RM16){
            reg = getRegisterCode(src.reg);
            rm = getRegisterCode(dst.reg);
        }
        else if(form->dst == OP_R8 || form->dst == OP_R16){
            reg = getRegisterCode(dst.reg);
            rm = getRegisterCode(src.reg);
        }
        else return -1;
    }
    else return -1;
    if(reg<0 || reg>7 || rm <0 || rm>7)return -1;
    return (mod << 6) | (reg << 3) | rm;
}

void parseOperand(Operand* op, const char* token) {
    static const char* names[] = {
        "AL","CL","DL","BL","AH","CH","DH","BH",
        "AX","CX","DX","BX","SP","BP","SI","DI",
        "CS","DS","SS","ES"
    };

    *op = (Operand){NULL_OPERAND, NONE, 0, 0};
    if (token == NULL || *token == '\0') return;

    // register or segment register
    for (int i = 0; i < 20; i++) {
        if (strcmp(token, names[i]) == 0) {
            op->reg  = (Register)i;
            op->type = (i >= CS) ? SEGMENT : REGISTER;
            op->size = (i < AX) ? 8 : 16;
            return;
        }
    }

    // memory
    int len = strlen(token);
    if (len >= 2 && token[0] == '[' && token[len - 1] == ']') {
        op->type = MEMORY;
        return;
    }

    // immediate
    if (isdigit((unsigned char)token[0]) ||
        (token[0] == '-' && isdigit((unsigned char)token[1]))) {
        op->type  = IMMEDIATE;
        int base  = (token[len - 1] == 'H') ? 16 : 10;   // 1234H = hex, 10 = decimal
        op->value = (int)strtol(token, NULL, base);       // strtol stops at the 'H'
    }
}

int encode(const InstructionForm* form, const instruction* inst, unsigned char* out){
    int n =0;
    unsigned char op = form->opcode;
    
    if (form->encoding == ENC_OPCODE_REG)
        op += getRegisterCode(inst->operand1.reg);
    else if (form->encoding == ENC_OPCODE_REG2)
        op += getRegisterCode(inst->operand2.reg);
    else if (form->encoding == ENC_OPCODE_SREG) {
        int s = getSegCode(inst->operand1.reg);
        if (s < 0) return -1;
        op += s << 3;
    }
    out[n++] = op;

    if(form->encoding == ENC_MODRM || form->encoding == ENC_MODRM_EXT){
        int modrm = calcModRM(form, inst);
        if(modrm <0) return -1;
        out[n++] = (unsigned char) modrm;
    }
    int val = inst->operand2.value;
    if(form->src == OP_IMM16){
        out[n++] = val & 0xFF;
        out[n++] = (val>>8) & 0xFF;
    }
    if(form->src == OP_IMM8) out[n++] = val &0xFF;
    return n;
}


int main(int argc, char** argv){
    if (argc < 2) { fprintf(stderr, "usage: %s input.asm [-o out.com] [-l listing.txt]\n", argv[0]); return 1; }
    const char* in_name  = argv[1];
    const char* out_name = "a.com";
    const char* lst_name = NULL;
    for (int i = 2; i + 1 < argc; i += 2) {
        if (!strcmp(argv[i], "-o")) out_name = argv[i + 1];
        if (!strcmp(argv[i], "-l")) lst_name = argv[i + 1];
    }
    FILE* ptr;
    FILE* out_ptr;

    char buffer[4096];
    
    out_ptr = fopen("out.txt", "w");
    ptr = fopen("test.asm", "r");
    
    if (ptr == NULL) {perror("Error opening test.asm");return 1;}
    if(out_ptr == NULL){perror("Error opening out.txt");return 1;}

    instruction program[MAX_INSTRUCTIONS];
    int instruction_count = 0;

    while (fgets(buffer, sizeof(buffer), ptr) != NULL && instruction_count < MAX_INSTRUCTIONS) {
        char* cmt = strchr(buffer, ';');
        if (cmt) *cmt = '\0';
        for (char* p = buffer; *p; p++) *p = toupper((unsigned char)*p);
        char* token;
        // Extract mnemonic
        token = strtok(buffer, " \t\n\r");

        if (token == NULL)continue;
        
        instruction* cur = &program[instruction_count];
        strncpy(cur->mnemonic, token, MAX_TOKEN_LENGTH - 1);
        cur->mnemonic[MAX_TOKEN_LENGTH - 1] = '\0';

        parseOperand(&cur->operand1, strtok(NULL, " ,\t\n\r"));
        parseOperand(&cur->operand2, strtok(NULL, " ,\t\n\r"));

        instruction_count++;

    }

    int addr = 0;
    for (int i = 0; i < instruction_count; i++) {
        instruction* in = &program[i];

        if (strcmp(in->mnemonic, "ORG") == 0) {      // directive: sets the start address, makes no bytes
            addr = in->operand1.value;
            continue;
        }

        const InstructionForm* form = findInstructionForm(*in);
        unsigned char bytes[8];
        int n = form ? encode(form, in, bytes) : -1;

        if (n < 0) {
            fprintf(out_ptr, "ERROR: cannot encode '%s'\n", in->mnemonic);
            continue;
        }

        fprintf(out_ptr, "%04X: ", addr);
        for (int j = 0; j < n; j++) fprintf(out_ptr, "%02X ", bytes[j]);
        fprintf(out_ptr, "\n");
        addr += n;
    }


    fclose(ptr);
    fclose(out_ptr);

    return 0;
}