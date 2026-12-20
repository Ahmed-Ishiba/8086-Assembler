#include <stdio.h>
#include <string.h>

#define MAX_TOKEN_LENGTH 16
#define MAX_INSTRUCTIONS 50
typedef enum {
    REG_AL = 0,
    REG_CL = 1,
    REG_DL = 2,
    REG_BL = 3,
    REG_AH = 4,
    REG_CH = 5,
    REG_DH = 6,
    REG_BH = 7,

    REG_AX = 8,
    REG_CX = 9,
    REG_DX = 10,
    REG_BX = 11,
    REG_SP = 12,
    REG_BP = 13,
    REG_SI = 14,
    REG_DI = 15,

    REG_CS = 16,
    REG_DS = 17,
    REG_SS = 18,
    REG_ES = 19,

    REG_NONE = -1
} Register;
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

#include <stdio.h>
#include <string.h>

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


typedef struct {
    char mnemonic[MAX_TOKEN_LENGTH];    
    char operand1[MAX_TOKEN_LENGTH];
    char operand2[MAX_TOKEN_LENGTH];
}instruction;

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
        char* token;
        // Extract mnemonic
        token = strtok(buffer, " \t\n\r");

        if (token == NULL)continue;
        
        strcpy(program[instruction_count].mnemonic, token);

        token = strtok(NULL, " ,\t\n\r");

        if (token != NULL)strcpy(program[instruction_count].operand1, token);

        else program[instruction_count].operand1[0] = '\0';

        // Extract operand 2
        token = strtok(NULL, " ,\t\n\r");

        if (token != NULL)strcpy(program[instruction_count].operand2, token);

        else program[instruction_count].operand2[0] = '\0';

        instruction_count++;

    }
    for (int i = 0; i < instruction_count; i++) {
        const char* opcode = get_opcode(program[i].mnemonic);

    }
    


    fclose(ptr);
    fclose(out_ptr);

    return 0;
}