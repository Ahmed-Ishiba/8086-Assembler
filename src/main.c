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
    
    out_ptr = fopen("/home/ahmed-ishiba/embedded_projects/8086-Assembler/src/out.txt", "w");
    ptr = fopen("/home/ahmed-ishiba/embedded_projects/8086-Assembler/src/test.asm", "r");
    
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