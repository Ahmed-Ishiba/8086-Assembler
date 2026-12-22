#include <stdio.h>
#include <string.h>
#include <ctype.h>
#include <stdlib.h>

#define MAX_TOKEN_LENGTH 16
#define MAX_INSTRUCTIONS 50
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
    OP_IMM16
} OperandPattern;
typedef enum {
    ENC_MODRM,
    ENC_MODRM_EXT,
    ENC_OPCODE_REG,
    ENC_FIXED,
    ENC_ACC_IMM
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
    {"MOV", OP_R8, OP_IMM8, 0xB0, ENC_OPCODE_REG, -1}
    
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
    
    if(form->encoding == ENC_OPCODE_REG)op+=getRegisterCode(inst->operand1.reg);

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


int main(){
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