Concurrent Hash Table Implementation
====================================

Author: Brandon Collins
Date: 11/15/2025

BUILD INSTRUCTIONS:
   1. Unzip the submission file
   2. Ensure commands.txt is in the same directory
   3. Run 'make' in terminal to compile
   4. Run './chash' to execute

FILE DESCRIPTIONS:
   - chash.c: Main program that reads commands.txt and coordinates thread execution
   - hash.c/hash.h: Hash table implementation with Jenkins hash function
   - rwlock.c/rwlock.h: Reader-writer lock implementation
   - Makefile: Build configuration

DESIGN DECISIONS:
   1. Priority Ordering: Uses a condition variable system to ensure threads execute 
      in strict priority order. Each thread waits for its turn, executes, then 
      signals the next thread.

   2. Reader-Writer Lock: Implements a writer-preference lock to prevent writer 
      starvation. Writers get priority over new readers when waiting.

   3. Hash Table Structure: Uses a linked list with insertion at the head for O(1) 
      insert operations. Prints are sorted by hash value using qsort.

   4. Thread Safety: All hash table operations are protected by appropriate locks.
      Logging is protected by a separate mutex to prevent interleaved log messages.

AI USAGE DISCLOSURE:
   I used Claude (Anthropic's AI assistant) to help with this assignment in the 
   following ways:

   1. Code Structure and Organization:
      - Prompt: "Help me structure a concurrent hash table program in C with 
      reader-writer locks and priority-based thread execution"
      - Used to understand how to organize the modular structure with separate 
      files for hash operations and lock implementation

   2. Reader-Writer Lock Implementation:
      - Prompt: "Implement a reader-writer lock in C with writer preference 
      to prevent writer starvation"
      - Used to understand the proper use of condition variables and mutexes
      - I verified the logic against the OSTEP textbook reference

   3. Priority Ordering Logic:
      - Prompt: "How do I ensure threads execute in strict priority order using 
      condition variables in pthreads"
      - Used to understand the wait/signal pattern for ordered execution

   4. Debugging Assistance:
      - Various prompts about thread synchronization issues and lock ordering
      - Helped identify potential race conditions in my initial implementation

   All code was reviewed, understood, and tested by me. I made modifications to 
   ensure it met the assignment specifications, particularly around the output 
   format and log message requirements.

KNOWN ISSUES:
   None at this time. Program compiles without warnings and produces expected output.

TESTING:
   Tested with the provided sample commands.txt file. All operations (insert, 
   delete, update, search, print) work correctly with proper lock acquisition 
   and release logging.