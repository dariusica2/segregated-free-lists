# Segregated Free Lists

This project implements a virtual **memory allocator** using the **Segregated Free Lists (SFL)** technique.  
It simulates a heap manager that organizes free memory blocks into size classes, improving allocation and deallocation performance.  


## Overview

The core of the implementation is the **heap_t** structure, which manages:
- *sfl*: an array of doubly-linked lists of free memory blocks, grouped by block size.
- *allocated_memory*: a doubly-linked list that stores currently allocated blocks.
- *size*: total memory managed by the heap.
- *hmax*: number of free lists (size classes).
- *free_blocks*: number of currently available (free) blocks.
- *type*: heap type (used for custom handling).

A helper structure **cmd_counter** keeps statistics about the heap operations:
- Number of mallocs (*n_malloc*)
- Number of fragmentations (*n_frag*)
- Number of frees (*n_free*)


## Data Structures

### Doubly Linked List (*doubly_linked_list_t*)
Each free/allocated list is implemented as a doubly-linked list.  
Nodes (*dll_node_t*) store:
- *data*: pointer to a *block_data* struct.
- *prev* / *next*: links to neighboring nodes.

### Block Metadata (*block_data*)
Each memory block is described by:
- *size*: the block size (8, 16, 32, ... bytes).
- *start*: the starting address of the block.
- *content*: allocated memory (for `WRITE` operations).

### Heap (*heap_t*)
- Vector of free lists (*sfl*).
- A list of allocated blocks (*allocated_memory*).
- Tracking info (total size, number of blocks, etc.).


## Functionality

The allocator supports the following operations (through commands):

### Heap Management
- **`INIT_HEAP <address> <n_lists> <bytes_per_list> <type>`**  
  Initializes the heap. The size of the heap is **n_lists * bytes_per_list**.  
  Each list is associated with a block size (powers of 2, starting from 8).

- **`DESTROY_HEAP`**  
  Frees all memory and destroys the heap.

### Memory Allocation
- **`MALLOC <bytes>`**  
  Allocates a block of memory of the requested size.  
  - If an exact-size block is available, it is taken directly.  
  - If not, a larger block may be **split** (fragmented), with the remaining part returned to free lists.  
  - If no suitable block exists, the allocator prints `Out of memory`.

- **Fragmentation** occurs when a larger block is split into an allocated block and a smaller free block. This increases *n_frag*.

### Memory Freeing
- **`FREE <address>`**  
  Frees the block starting at the given address.  
  - If the address is invalid, prints `Invalid free`.  
  - Freed blocks are placed back into the appropriate free list (or a new class is created if needed).

### Memory Inspection
- **`DUMP_MEMORY`**  
  Prints current heap status:  
  - Total, allocated, and free memory.  
  - Number of blocks allocated/freed.  
  - Free list contents by class size.  
  - Allocated blocks with their start addresses and sizes.  

### Data Operations
- **`WRITE <address> "<text>" <n_bytes>`**  
  Writes a string into memory starting at the given address.  
  If there isn’t enough continuous allocated memory, a segmentation fault is raised.

- **`READ <address> <n_bytes>`**  
  Reads and prints *n_bytes* of text from memory starting at the given address.  
  If insufficient continuous memory exists, a segmentation fault is raised.


## Example of Workflow

1. Initialize heap with lists and block sizes.  
2. Allocate memory with `MALLOC` commands.  
3. Write data into allocated blocks with `WRITE`.  
4. Read back the data with `READ`.  
5. Free blocks with `FREE`.  
6. Inspect memory state with `DUMP_MEMORY`.  
7. Destroy heap with `DESTROY_HEAP`.  


## Implementation Notes

- Block sizes in the heap are **powers of 2** starting from 8.  
- Sorting of block classes is done with **selection sort** (inefficient, but functional).  
- *dll_add_node_by_address* ensures blocks are ordered by their memory addresses.  
- Every *WRITE* and *READ* operation carefully checks for continuous memory regions to avoid segmentation faults.  
- The allocator demonstrates fundamental principles of **dynamic memory management**.


## Reflections

From the original notes:
- Sorting with selection sort is not optimal; a more efficient insertion strategy could be used.  
- Working with doubly-linked lists and void pointers improved familiarity with pointer manipulation in C.  
- The project emphasizes the importance of consistent memory allocation and deallocation.
