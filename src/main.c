#include <stdio.h>
#include <string.h>

#define MAX_TOKEN_LENGTH 16
#define MAX_INSTRUCTIONS 50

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
        printf("Instruction %d:\n", i + 1);
        printf("Mnemonic: %s\n", program[i].mnemonic);
        printf("Operand 1: %s\n", program[i].operand1);
        printf("Operand 2: %s\n\n", program[i].operand2);
    }
    fclose(ptr);
    fclose(out_ptr);

    return 0;
}