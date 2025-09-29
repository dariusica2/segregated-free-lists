#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// general structure of a node
typedef struct dll_node_t {
	void *data;
	struct dll_node_t *prev, *next;
} dll_node_t;

// list structure
typedef struct doubly_linked_list_t {
	dll_node_t *head;
	unsigned int data_size;
	unsigned int size;
	int class_size; // size of different block classes (8, 16, 32 etc)
} doubly_linked_list_t;

// function that creates and returns a doubly-linked list
doubly_linked_list_t *dll_create(unsigned int data_size)
{
	doubly_linked_list_t *dll = calloc(1, sizeof(doubly_linked_list_t));
	if (!dll) {
		fprintf(stderr, "Allocation error\n");
		exit(-1);
	}
	dll->data_size = data_size;
	return dll;
}

// function that adds a node to a certain position in the list
void
dll_add_nth_node(doubly_linked_list_t *list, unsigned int n, const void *data)
{
	dll_node_t *current_node, *previous_node;
	if (!list)
		return;
	if (n > list->size)
		n = list->size;
	dll_node_t *new_node = malloc(sizeof(*new_node));
	if (!new_node) {
		fprintf(stderr, "Allocation failure\n");
		exit(-1);
	}
	new_node->data = malloc(list->data_size);
	if (!new_node->data) {
		fprintf(stderr, "Allocation failure\n");
		exit(-1);
	}
	memcpy(new_node->data, data, list->data_size);
	if (list->size == 0) {
		list->head = new_node;
		new_node->next = NULL;
		new_node->prev = NULL;
		list->size++;
		return;
	}
	if (list->size > 0) {
		previous_node = NULL;
		current_node = list->head;
		for (unsigned int i = 0; i < n; i++) {
			previous_node = current_node;
			current_node = current_node->next;
		}
		new_node->next = current_node;
		new_node->prev = previous_node;
		if (!previous_node) {
			current_node->prev = new_node;
			list->head = new_node;
		}
		if (!current_node)
			previous_node->next = new_node;
		if (previous_node && current_node) {
			current_node->prev = new_node;
			previous_node->next = new_node;
		}
		list->size++;
	}
}

// function that removes a node from a certain position in the list
dll_node_t *dll_remove_nth_node(doubly_linked_list_t *list, unsigned int n)
{
	dll_node_t *current_node, *previous_node;
	if (!list || list->size == 0)
		return NULL;
	if (n > list->size - 1)
		n = list->size - 1;
	previous_node = NULL;
	current_node = list->head;
	for (unsigned int i = 0; i < n ; i++) {
		previous_node = current_node;
		current_node = current_node->next;
	}
	if (!previous_node) {
		list->head = current_node->next;
		if (current_node->next)
			current_node->next->prev = NULL;
	} else {
		previous_node->next = current_node->next;
		if (current_node->next)
			current_node->next->prev = previous_node;
	}
	list->size--;
	return current_node;
}

// function that frees the allocated memory for the list
void dll_free(doubly_linked_list_t **pp_list)
{
	dll_node_t *current_node, *previous_node;
	previous_node = NULL;
	current_node = (*pp_list)->head;
	for (unsigned int i = 0; i <= (*pp_list)->size; i++) {
		if (previous_node) {
			free(previous_node->data);
			free(previous_node);
		}
		if (current_node) {
			previous_node = current_node;
			current_node = current_node->next;
		}
	}
	free(*pp_list);
	*pp_list = NULL;
}

// structure for the information inside a memory block
typedef struct block_data {
	int size; // size of a block (8, 16, 32 etc)
	int start; // the address at which the block starts
	char *content; // for the WRITE and READ functions
} block_data;

typedef struct cmd_counter {
	int n_malloc; // total number of mallocs
	int n_frag; // total number of fragmentations
	int n_free; // total number of frees
} cmd_counter;

typedef struct heap_t {
	doubly_linked_list_t **sfl; // array of lists of "free" blocks
	doubly_linked_list_t *allocated_memory; // list of "allocated" blocks
	unsigned int size; // total number of bytes in the pool
	unsigned int hmax; // number of lists
	unsigned int free_blocks; // number of total "free" blocks
	int type;
} heap_t;

// function that returns the initial heap
heap_t *init_heap(int address, int n_lists, int n_bytes_l, int type)
{
	heap_t *heap = malloc(sizeof(heap_t));
	if (!heap) {
		fprintf(stderr, "Allocation failure\n");
		exit(-1);
	}
	heap->size = n_lists * n_bytes_l; // total number of bytes
	heap->hmax = n_lists;
	heap->free_blocks = 0; // initially none
	heap->type = type;
	heap->sfl = malloc(heap->hmax * sizeof(doubly_linked_list_t *));
	if (!heap->sfl) {
		fprintf(stderr, "Allocation failure\n");
		exit(-1);
	}
	for (unsigned int i = 0; i < heap->hmax; i++)
		heap->sfl[i] = dll_create(sizeof(block_data));
	heap->allocated_memory = dll_create(sizeof(block_data));
	// giving each node a start-address and a size
	int size = 8;
	for (unsigned int i = 0 ; i < heap->hmax ; i++) {
		doubly_linked_list_t *bucket = heap->sfl[i];
		bucket->class_size = size; // (8, 16, 32 etc initially)
		int j = 0;
		while (j < n_bytes_l / size) {
			block_data new_info; // information for each block
			new_info.size = size;
			new_info.start = address;
			dll_add_nth_node(bucket, bucket->size, &new_info);
			heap->free_blocks++;
			address = address + size;
			j++;
		}
		size = size * 2; // sizes are initially powers of 2, starting with 8
	}
	return heap;
}

// function that dumps the memory
void dump_memory(heap_t *heap, cmd_counter *cnt)
{
	// goes through the allocated-memory list and calculates the used memory
	int used_memory = 0;
	dll_node_t *curr;
	curr = heap->allocated_memory->head;
	while (curr) {
		block_data *data = (block_data *)curr->data;
		used_memory = used_memory + data->size;
		curr = curr->next;
	}
	printf("+++++DUMP+++++\n");
	printf("Total memory: %d bytes\n", heap->size);
	printf("Total allocated memory: %d bytes\n", used_memory);
	printf("Total free memory: %d bytes\n", heap->size - used_memory);
	printf("Free blocks: %d\n", heap->free_blocks);
	printf("Number of allocated blocks: %d\n", heap->allocated_memory->size);
	printf("Number of malloc calls: %d\n", cnt->n_malloc);
	printf("Number of fragmentations: %d\n", cnt->n_frag);
	printf("Number of free calls: %d\n", cnt->n_free);
	// goes through the lists of "free" blocks
	for (unsigned int i = 0 ; i < heap->hmax ; i++) {
		curr = heap->sfl[i]->head;
		if (curr) {
			printf("Blocks with %d bytes - ", heap->sfl[i]->class_size);
			printf("%d free block(s) :", heap->sfl[i]->size);
			while (curr) {
				block_data *data = (block_data *)curr->data;
				printf(" 0x%x", data->start);
				curr = curr->next;
			}
			printf("\n");
		}
	}
	// goes through the list of "allocated" blocks
	printf("Allocated blocks :");
	curr = heap->allocated_memory->head;
	while (curr) {
		block_data *data = (block_data *)curr->data;
		printf(" (0x%x - %d)", data->start, data->size);
		curr = curr->next;
	}
	printf("\n");
	printf("-----DUMP-----\n");
}

// function that sorts the class sizes from smallest to greatest
void sort_heap_dimensions(heap_t *heap)
{
	for (unsigned int i = 0 ; i < heap->hmax - 1 ; i++) {
		unsigned int min_index = i;
		for (unsigned int j = i + 1 ; j < heap->hmax ; j++) {
			if (heap->sfl[j]->class_size < heap->sfl[min_index]->class_size)
				min_index = j;
		}
		if (min_index != i) {
			doubly_linked_list_t *tmp = heap->sfl[i];
			heap->sfl[i] = heap->sfl[min_index];
			heap->sfl[min_index] = tmp;
		}
	}
}

// function that adds nodes to a list, from smallest address to greatest
void dll_add_node_by_address(doubly_linked_list_t *list, block_data *new_data)
{
	dll_node_t *curr;
	curr = list->head;
	int j = 0;
	while (curr) {
		// searches for the first address thats greater than the one to insert
		if (new_data->start < ((block_data *)curr->data)->start)
			break;
		j++;
		curr = curr->next;
	}
	dll_add_nth_node(list, j, new_data);
}

// function that adds a node of an existing class to the allocated memory
void malloc_function_existing_class(heap_t *heap, unsigned int *i)
{
	dll_node_t *removed;
	removed = heap->sfl[*i]->head; // removes first node from the list
	block_data *copied_data = (block_data *)removed->data; // copies data
	// allocates memory for char array, allocated size is the size of the block
	copied_data->content = malloc(copied_data->size);
	if (!copied_data->content) {
		fprintf(stderr, "Allocation failure\n");
		exit(-1);
	}
	dll_add_node_by_address(heap->allocated_memory, copied_data);
	removed = dll_remove_nth_node(heap->sfl[*i], 0);
	free(removed->data);
	free(removed);
	heap->free_blocks--;
}

// function that creates an extra class size in the "heap"
void create_new_class(heap_t *heap, int *class_size)
{
	doubly_linked_list_t **tmp;
	// adds memory for another list
	tmp = realloc(heap->sfl, (heap->hmax + 1) * sizeof(doubly_linked_list_t *));
	if (!tmp) {
		fprintf(stderr, "Allocation error");
		exit(-1);
	}
	heap->sfl = tmp;
	heap->hmax++;
	heap->sfl[heap->hmax - 1] = dll_create(sizeof(block_data)); // creates list
	heap->sfl[heap->hmax - 1]->class_size = *class_size;
	sort_heap_dimensions(heap); // sorts class sizes from smallest to greatest
}

// function that splits a block, adds a part to allocated memory, rest to free
void malloc_function_missing_class(heap_t *heap, unsigned int *i, int *n_bytes)
{
	dll_node_t *removed;
	removed = heap->sfl[*i]->head;
	block_data *copied_data, *allocated_data, *free_data;
	copied_data = (block_data *)removed->data;
	allocated_data = malloc(sizeof(block_data));
	if (!allocated_data) {
		fprintf(stderr, "Allocation error");
		exit(-1);
	}
	free_data = malloc(sizeof(block_data));
	if (!free_data) {
		fprintf(stderr, "Allocation error");
		exit(-1);
	}
	// block of info for node going to allocated memory
	allocated_data->start = copied_data->start;
	allocated_data->size = *n_bytes;
	allocated_data->content = malloc(allocated_data->size);
	if (!allocated_data->content) {
		fprintf(stderr, "Allocation error");
		exit(-1);
	}
	// block of info for node going to the free list
	free_data->start = copied_data->start + *n_bytes;
	free_data->size = copied_data->size - *n_bytes;
	dll_add_node_by_address(heap->allocated_memory, allocated_data);
	// removes first node
	removed = dll_remove_nth_node(heap->sfl[*i], 0);
	free(removed->data);
	free(removed);
	free(allocated_data);
	heap->free_blocks--;
	// searches for an already existing class in the segregated free list
	for (unsigned int i = 0 ; i < heap->hmax ; i++) {
		if (free_data->size == heap->sfl[i]->class_size) {
			dll_add_node_by_address(heap->sfl[i], free_data);
			heap->free_blocks++;
			free(free_data);
			return; // exits function if it finds one
		}
	}
	// if it doesnt find a class, it creates one
	create_new_class(heap, &free_data->size);
	for (unsigned int i = 0 ; i < heap->hmax ; i++) {
		if (free_data->size == heap->sfl[i]->class_size) {
			dll_add_nth_node(heap->sfl[i], 0, free_data); // is first node
			heap->free_blocks++;
			free(free_data);
			return;
		}
	}
}

// function for allocating blocks of memory
void malloc_function(heap_t *heap, int n_bytes, cmd_counter *cnt)
{
	for (unsigned int i = 0 ; i < heap->hmax ; i++) {
		if (n_bytes > heap->sfl[i]->class_size) {
			continue;
		} else if (n_bytes == heap->sfl[i]->class_size && heap->sfl[i]->head) {
			malloc_function_existing_class(heap, &i);
			cnt->n_malloc++;
			return; // if a class already exists
		} else if (n_bytes < heap->sfl[i]->class_size && heap->sfl[i]->head) {
			malloc_function_missing_class(heap, &i, &n_bytes);
			cnt->n_malloc++;
			cnt->n_frag++;
			return; // if a class can be created
		}
	}
	printf("Out of memory\n"); // if the wanted amount of memory is too big
}

// function that returns blocks from allocated memory to free list
void free_function(heap_t *heap, int address, cmd_counter *cnt)
{
	block_data *freed_data;
	dll_node_t *curr, *removed;
	// checks for address in allocated memory list
	curr = heap->allocated_memory->head;
	unsigned int j = 0;
	while (curr) {
		if (((block_data *)curr->data)->start == address) {
			freed_data = ((block_data *)curr->data);
			break;
		}
		curr = curr->next;
		j++;
	}
	// if said address is not found, error message
	if (j == heap->allocated_memory->size) {
		printf("Invalid free\n");
		return;
	}
	// frees memory allocated for char array
	free(freed_data->content);
	// node is removed from allocated memory list
	removed = dll_remove_nth_node(heap->allocated_memory, j);
	// class for node is searched
	for (unsigned int i = 0 ; i < heap->hmax ; i++) {
		if (freed_data->size == heap->sfl[i]->class_size) {
			dll_add_node_by_address(heap->sfl[i], freed_data);
			heap->free_blocks++;
			cnt->n_free++;
			free(removed->data);
			free(removed);
			return; // if class is found, it exits function
		}
	}
	// if a class is not found, it creates one
	create_new_class(heap, &freed_data->size);
	for (unsigned int k = 0 ; k < heap->hmax ; k++)
		if (freed_data->size == heap->sfl[k]->class_size) {
			dll_add_nth_node(heap->sfl[k], 0, freed_data);
			heap->free_blocks++;
			cnt->n_free++;
		}
	free(removed->data);
	free(removed);
}

// function that calculates the continuous memory from an address onward
int calculate_continuous_memory(heap_t *heap, int address)
{
	dll_node_t *curr = heap->allocated_memory->head;
	int ok = 0;
	int cont_memory = 0;
	while (curr) {
		block_data *data = curr->data;
		int next_address = data->start + data->size;
		if (ok == 1)
			cont_memory = cont_memory + data->size;
		if (data->start <= address && address < next_address) {
			ok = 1;
			cont_memory = next_address - address;
		}
		if (curr->next)
			if (next_address != ((block_data *)curr->next->data)->start)
				ok = 0;
		curr = curr->next;
	}
	return cont_memory;
}

// function that writes a char array in one or multiple nodes
int write_function(heap_t *heap, int address, char *text, int n_bytes)
{
	// checking if enough memory exists
	int cont_memory = calculate_continuous_memory(heap, address);
	if (n_bytes > (int)strlen(text))
		n_bytes = (int)strlen(text);
	if (cont_memory < n_bytes) {
		printf("Segmentation fault (core dumped)\n");
		return 0;
	}
	// getting to the node with the given address
	dll_node_t *curr = heap->allocated_memory->head;
	while (curr) {
		block_data *data = curr->data;
		if (data->start <= address && address < data->start + data->size)
			break;
		curr = curr->next;
	}
	// copying text info to node(s)
	int length = n_bytes;
	while (curr && length > 0) {
		block_data *data = curr->data;
		// by how many blocks is it away from its start address
		int offset = address - data->start;
		// capacity of a block
		int bytestowrite = data->size - offset;
		// checks if length is shorter than capacity
		if (bytestowrite > length)
			bytestowrite = length;
		memcpy(data->content + offset, text, bytestowrite);
		// update values
		length = length - (data->size - offset);
		text = text + (data->size - offset);
		curr = curr->next;
		if (curr)
			address = ((block_data *)curr->data)->start;
	}
	return 1;
}

// function that reads a char array from one or multiple nodes
int read_function(heap_t *heap, int address, int n_bytes)
{
	// checking if enough memory exists
	int cont_memory = calculate_continuous_memory(heap, address);
	if (cont_memory < n_bytes) {
		printf("Segmentation fault (core dumped)\n");
		return 0;
	}
	// getting to the node with the given address
	dll_node_t *curr = heap->allocated_memory->head;
	while (curr) {
		block_data *data = curr->data;
		if (data->start <= address && address < data->start + data->size)
			break;
		curr = curr->next;
	}
	// copying text info to node(s)
	int length = n_bytes;
	while (curr && length > 0) {
		block_data *data = curr->data;
		// by how many blocks is it away from its start address
		int offset = address - data->start;
		// read-capacity of a block
		int bytestoread = data->size - offset;
		// checks if length is shorter than read-capacity
		if (bytestoread > length)
			bytestoread = length;
		// prints information character by character
		for (int i = offset ; i < offset + bytestoread ; i++)
			printf("%c", data->content[i]);
		// update values
		length = length - (data->size - offset);
		curr = curr->next;
		if (curr)
			address = ((block_data *)curr->data)->start;
	}
	printf("\n");
	return 1;
}

// function that frees the memory
void destroy_heap(heap_t *heap)
{
	for (unsigned int i = 0 ; i < heap->hmax ; i++)
		dll_free(&heap->sfl[i]);
	dll_node_t *current_node, *previous_node;
	previous_node = NULL;
	current_node = heap->allocated_memory->head;
	for (unsigned int i = 0; i <= heap->allocated_memory->size; i++) {
		if (previous_node) {
			// only allocated blocks have allocated memory for char array
			free(((block_data *)previous_node->data)->content);
			free(previous_node->data);
			free(previous_node);
		}
		if (current_node) {
			previous_node = current_node;
			current_node = current_node->next;
		}
	}
	free(heap->allocated_memory);
	heap->allocated_memory = NULL;
	free(heap->sfl);
	free(heap);
}

int main(void)
{
	char *command;
	command = malloc(600 * sizeof(char));
	if (!command) {
		fprintf(stderr, "Allocation error");
		exit(-1);
	}
	heap_t *heap = NULL;
	cmd_counter *cnt = malloc(sizeof(cmd_counter));
	if (!cnt) {
		fprintf(stderr, "Allocation error");
		exit(-1);
	}
	cnt->n_malloc = 0;
	cnt->n_frag = 0;
	cnt->n_free = 0;
	while (1) {
		fgets(command, 600, stdin);
		if (strncmp(command, "INIT_HEAP", 9) == 0) {
			int address, n_lists, n_bytes_l, type;
			if (sscanf(command, "%*s%x%d", &address, &n_lists) == 2)
				if (sscanf(command, "%*s%*x%*d%d%d", &n_bytes_l, &type) == 2)
					heap = init_heap(address, n_lists, n_bytes_l, type);
		} else if (strncmp(command, "DUMP_MEMORY", 11) == 0) {
			dump_memory(heap, cnt);
		} else if (strncmp(command, "MALLOC", 6) == 0) {
			int n_bytes;
			if (sscanf(command, "%*s%d", &n_bytes) == 1)
				malloc_function(heap, n_bytes, cnt);
		} else if (strncmp(command, "FREE", 4) == 0) {
			int address;
			if (sscanf(command, "%*s%x", &address) == 1)
				free_function(heap, address, cnt);
		} else if (strncmp(command, "DESTROY_HEAP", 12) == 0) {
			destroy_heap(heap);
			break;
		} else if (strncmp(command, "WRITE", 5) == 0) {
			int address, bytes;
			char text[601];
			if (sscanf(command, "%*s%x", &address) == 1)
				if (sscanf(command, "%*s%*x \"%[^\"]\"%d", text, &bytes) == 2) {
					if (!write_function(heap, address, text, bytes)) {
						dump_memory(heap, cnt);
						destroy_heap(heap);
						break;
					}
			}
		} else if (strncmp(command, "READ", 4) == 0) {
			int address, n_bytes;
			if (sscanf(command, "%*s%x%d", &address, &n_bytes) == 2) {
				if (!read_function(heap, address, n_bytes)) {
					dump_memory(heap, cnt);
					destroy_heap(heap);
					break;
				}
			}
		}
	}
	free(cnt);
	free(command);
}
