Explain what this header file does:

Include Guard (#ifndef WHISPERLINK_H):

    Prevents the header from being included multiple times

    Essential to avoid compilation errors

Sections:

    Includes: All libraries our program needs

    Constants: Fixed values (MAX lengths, HTTP codes)

    Type Definitions: Custom data structures (User, Message)

    Function Declarations: "Promises" of functions we'll implement

    Global Variables: Shared variables between files

Why header files are important:

    Separate interface (declaration) from implementation

    Allow multiple C files to share functions

    Make code more organized and maintainable
