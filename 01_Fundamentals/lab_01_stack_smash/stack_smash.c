#include <stdio.h>
#include <string.h>

/*
 * Lab: Stack Smashing
 * 
 * Goal: Overwrite the return address of a function to jump to 'hacker_function'.
 * 
 * Compile with: gcc -fno-stack-protector -z execstack stack_smash.c -o stack_smash
 * (Note: Modern compilers add protections. We disable them to learn.)
 */

void hacker_function() {
    printf("\n[!!!] YOU HAVE BEEN HACKED! [!!!]\n");
    printf("Control flow hijacked successfully.\n");
}

void vulnerable_function(char *input) {
    char buffer[64];
    
    /* 
     * VULNERABILITY: strcpy does not check length.
     * If input is > 64 bytes, it overflows 'buffer'.
     * It will overwrite the Saved Frame Pointer (SFP) and then the Return Address.
     */
    strcpy(buffer, input);
    
    printf("Buffer content: %s\n", buffer);
}

int main(int argc, char **argv) {
    if (argc != 2) {
        printf("Usage: %s <payload>\n", argv[0]);
        return 1;
    }

    printf("Address of hacker_function: %p\n", hacker_function);
    printf("Calling vulnerable_function...\n");
    
    vulnerable_function(argv[1]);
    
    printf("Exiting normally.\n");
    return 0;
}
