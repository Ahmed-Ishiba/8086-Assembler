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
    const char mnemonic[MAX_TOKEN_LENGTH];    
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

    // MOV r/m16, imm16
    {"MOV", OP_RM16, OP_IMM16, 0xC7, ENC_MODRM_EXT, 0},

    // MOV r8, imm8
    {"MOV", OP_R8, OP_IMM8, 0xB0, ENC_OPCODE_REG, -1},

    // MOV r16, imm16
    {"MOV", OP_R16, OP_IMM16, 0xB8, ENC_OPCODE_REG, -1}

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
const char* get_opcode(const char* mnemonic) {

    switch (mnemonic[0]) {

        case 'A':
            if (!strcmp(mnemonic, "ADD")) return "00-05";
            if (!strcmp(mnemonic, "ADC")) return "10-15";
            if (!strcmp(mnemonic, "AND")) return "20-25";
            break;

        case 'C':
            if (!strcmp(mnemonic, "CALL")) return "E8, 9A, FF/2, FF/3";
            if (!strcmp(mnemonic, "CLC")) return "F8";
            if (!strcmp(mnemonic, "STC")) return "F9";
            if (!strcmp(mnemonic, "CMC")) return "F5";
            if (!strcmp(mnemonic, "CLD")) return "FC";
            if (!strcmp(mnemonic, "STD")) return "FD";
            if (!strcmp(mnemonic, "CLI")) return "FA";
            if (!strcmp(mnemonic, "STI")) return "FB";
            if (!strcmp(mnemonic, "CMPSB")) return "A6";
            if (!strcmp(mnemonic, "CMPSW")) return "A7";
            break;

        case 'D':
            if (!strcmp(mnemonic, "DEC")) return "48-4F, FE/1, FF/1";
            if (!strcmp(mnemonic, "DIV")) return "F6/6, F7/6";
            break;

        case 'E':
            if (!strcmp(mnemonic, "ESC")) return "D8-DF";
            break;

        case 'H':
            if (!strcmp(mnemonic, "HLT")) return "F4";
            break;

        case 'I':
            if (!strcmp(mnemonic, "IDIV")) return "F6/7, F7/7";
            if (!strcmp(mnemonic, "IMUL")) return "F6/5, F7/5";
            if (!strcmp(mnemonic, "INC")) return "40-47, FE/0, FF/0";
            if (!strcmp(mnemonic, "INT")) return "CC, CD, CE";
            if (!strcmp(mnemonic, "IRET")) return "CF";
            if (!strcmp(mnemonic, "IN")) return "E4, E5, EC, ED";
            break;

        case 'J':
            if (!strcmp(mnemonic, "JMP")) return "EB, E9, EA, FF/4, FF/5";
            if (!strcmp(mnemonic, "JC")) return "72";
            if (!strcmp(mnemonic, "JNC")) return "73";
            if (!strcmp(mnemonic, "JZ")) return "74";
            if (!strcmp(mnemonic, "JNZ")) return "75";
            if (!strcmp(mnemonic, "JS")) return "78";
            if (!strcmp(mnemonic, "JNS")) return "79";
            if (!strcmp(mnemonic, "JO")) return "70";
            if (!strcmp(mnemonic, "JNO")) return "71";
            break;

        case 'L':
            if (!strcmp(mnemonic, "LEA")) return "8D";
            if (!strcmp(mnemonic, "LODSB")) return "AC";
            if (!strcmp(mnemonic, "LODSW")) return "AD";
            break;

        case 'M':
            if (!strcmp(mnemonic, "MOV")) return "88-8B, C6-C7, B0-BF, A0-A3, 8C-8E";
            if (!strcmp(mnemonic, "MOVSB")) return "A4";
            if (!strcmp(mnemonic, "MOVSW")) return "A5";
            if (!strcmp(mnemonic, "MUL")) return "F6/4, F7/4";
            break;

        case 'N':
            if (!strcmp(mnemonic, "NOT")) return "F6/2, F7/2";
            if (!strcmp(mnemonic, "NOP")) return "90";
            break;

        case 'O':
            if (!strcmp(mnemonic, "OR")) return "08-0D";
            if (!strcmp(mnemonic, "OUT")) return "E6, E7, EE, EF";
            break;

        case 'P':
            if (!strcmp(mnemonic, "PUSH")) return "50-57, FF/6, 06, 0E, 16, 1E";
            if (!strcmp(mnemonic, "POP")) return "58-5F, 8F/0, 07, 17, 1F";
            break;

        case 'R':
            if (!strcmp(mnemonic, "RET")) return "C2, C3, CA, CB";
            if (!strcmp(mnemonic, "ROL")) return "D0-D3 /0";
            if (!strcmp(mnemonic, "ROR")) return "D0-D3 /1";
            if (!strcmp(mnemonic, "RCL")) return "D0-D3 /2";
            if (!strcmp(mnemonic, "RCR")) return "D0-D3 /3";
            break;

        case 'S':
            if (!strcmp(mnemonic, "SUB")) return "28-2D";
            if (!strcmp(mnemonic, "SBB")) return "18-1D";
            if (!strcmp(mnemonic, "SAL")) return "D0-D3 /4";
            if (!strcmp(mnemonic, "SHL")) return "D0-D3 /4";
            if (!strcmp(mnemonic, "SHR")) return "D0-D3 /5";
            if (!strcmp(mnemonic, "SAR")) return "D0-D3 /7";
            if (!strcmp(mnemonic, "SCASB")) return "AE";
            if (!strcmp(mnemonic, "SCASW")) return "AF";
            break;

        case 'T':
            if (!strcmp(mnemonic, "TEST")) return "84-85, A8-A9, F6/0, F7/0";
            break;

        case 'W':
            if (!strcmp(mnemonic, "WAIT")) return "9B";
            break;

        case 'X':
            if (!strcmp(mnemonic, "XCHG")) return "86-87, 90-97";
            if (!strcmp(mnemonic, "XOR")) return "30-35";
            break;
    }

    return NULL;
}
*/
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
    static const char* type_name[] = {"REG","SEG","IMM","MEM","NONE"};
    for (int i = 0; i < instruction_count; i++) {
        const char* opcode = get_opcode(program[i].mnemonic);
        fprintf(out_ptr, "%-6s | %-4s reg=%2d val=%04X | %-4s reg=%2d val=%04X | opcode: %s\n",
            program[i].mnemonic,
            type_name[program[i].operand1.type], program[i].operand1.reg, program[i].operand1.value,
            type_name[program[i].operand2.type], program[i].operand2.reg, program[i].operand2.value,
            opcode ? opcode : "(none)");
    }
    


    fclose(ptr);
    fclose(out_ptr);

    return 0;
}