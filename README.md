# 8086 Assembler

to start off I wanted to first test slicing and file reading and writing after that I started tokenizing and currently I am storing the tokenized instructions in a struct instruction array and will see if this is a good method or no (it seems promising)  
now i plan on implementing some kind of LUT in order to translate the mnemonics  

translating the mnemonics turned out to be more of a challange than I tought, I just have a simple look up table right now but might remove it and implement a bigger table or maybe just add conditions for each instruction so we know which opcode do we use exactly

Honestly I don't know why I had 2 functions that just parse the register and they don't even identify the size or if it was Immediate or memory, last commit I wrote the parse Operand function that fills all the operand fields, don't judge me I know I am dumb

ok now we move on to the hard part, I made chatgpt write the lookup table and then I discovered that some instructions have more than one opcode thank you microprocessors professor for not telling me something like this, anyway i am kinda stumped on what to do so i am researching a bit, i thought about maybe adding conditions that check the operands and then decide but i feel like there is a more efficient way, I think by now it is very clear that I have zero knowledge about this so I will try to learn more

Encoding the MOV instructions is a success what is left to do is edit some functions in order to support all instructions, the changes should be simple first thing is to ofcourse to include the instructions in the lookup table I made (which will be done by AI because I am too lazy) then I think i must modify the calcModRM function to support memory access and segment registers as well as the encode function

ok nice progress i supported all instructions except the PUSH/POP, shift instructions and the XCHG. I tested the code and it generated the correct output

Everything should be working but i am too scared to try lmao, to summarize this is what i modified in order to support shift registers:  

- added get segment number to get segment binary
- added the instructions into the lookup table obviously
- edited the encoding function to correctly identify a normal register from a segment register

Let's test now!

ok it works perfectly so as a break i will implement the argv and argc so i can pass the file to it, then I will implement the memory addressing as well as the:labels and jumps which should introduce the concept of 2 pass assemblers that i heard about, directives and IN/OUT
