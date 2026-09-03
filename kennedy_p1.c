#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "node.h"

short start_state = -1;
unsigned short num_states = 0;
unsigned short num_transitions = 0;
bool has_accept = false;
unsigned short num_args;	// global version of argc

typedef struct accept_table {		// hashset indexed by state
	short *state;
	bool *is_accepted;
} accept_table;
accept_table a_table;
unsigned short a_table_len;

typedef struct transition_table {	// hashset indexed by state and input character
	short *state;
	char *input;
	node **possible_states;
	char **str;		// what was the string being read at that point by that state?
} transition_table;
transition_table t_table;
unsigned short t_table_len;

node *end_states;			// linked list to keep track of all possible end states

unsigned short log_error(char* msg, char* line) {
	fprintf(stderr, "Error: %s\n", msg);
	if(line != NULL) { 
		fprintf(stderr, "└── At line: \"%s\"\n\n", line);
		fprintf(stderr, "Note: accepted formats are the following:\n\tstate\t<state_num>\n\tstate\t<state_num>\t<accept/start>\n\ttransition\t<state_num>\t<character>\t<state_num>\n");
		fprintf(stderr, "Please ensure that each field is spaced correctly using a tab.\n");
	}
	return 1;
}

unsigned short is_nonnumeric(char *c) {
	for(; *c != '\0'; c++) {	
		if(*c < 48 || *c > 57) {
			return 1;
		}
	}
	return 0;
}

/*
 *	Validates a line of the file. Returns either 0 (no errors deteced) or 1 (errors detected)
 */
unsigned short validate_line(char* line) {
	char cpy[strlen(line)];
	strcpy(cpy, line);
	char *spec = strtok(cpy, "\t");
	spec[strcspn(spec, "\n\r ")] = '\0';
	if(strcmp(spec, "state") != 0 && strcmp(spec, "transition") != 0) { 
		return log_error("invalid instruction.", line); 
	}
	char *state = strtok(NULL, "\t");
	if(state == NULL) { return log_error("too few arguments.", line); }
	state[strcspn(state, "\r\n")] = '\0';
	unsigned short state_num = strtol(state, NULL, 10); 
	if(is_nonnumeric(state) || strtol(state, NULL, 10) < 0 || strtol(state, NULL, 10) > 1000) { return log_error("invalid state. Please provide a number {0, 1000}.", line); }						
	// state spec logic
	if(strcmp(spec, "state") == 0) {
		num_states++;	
		char *status = strtok(NULL, "");	// grabs rest of entire string
		if(status == NULL) { return 0; }
		if(strstr(status, "start") != NULL) {
			if(start_state > -1) { return log_error("more than one start state specified.", line); }
			start_state = state_num;	
		}	
		if(strstr(status, "accept") != NULL) {
			has_accept = true;
		}
	} 
	// transition spec logic
	else if (strcmp(spec, "transition") == 0) {
		num_transitions++;
		char *input = strtok(NULL, "\t");
		if(input == NULL) { return log_error("too few arguments.", line); }
		for(char *i = input; *i != '\0'; i++) {	
			if(!((*i >= 48 && *i <= 57) || *i == 69 || (*i >= 97 && *i <= 122)) || strlen(input) > 1) { 
				return log_error("character not recognized as part language. Please use a single character in {a,z}, E, or {0,9}.", line); 
			}
		}
		char *new_state = strtok(NULL, "\t");
		if(new_state == NULL) { return log_error("too few arguments.", line); }
		new_state[strcspn(new_state, "\r\n")] = '\0';
		if(is_nonnumeric(new_state) || strtol(new_state, NULL, 10) < 0 || strtol(new_state, NULL, 10) > 1000) { return log_error("invalid state. Please provide a number {0, 1000}.", line); }
	}
	return 0;	
}

/*
 *	Allocates space for and initializes data structures with proper blank values;
 */
void init() {
	/* 	we're technically overcounting here since we only need the num of unique states. 
	 * 	however, since its hard to get the number of unique states without an extra data structure,
	 * 	we assume worst case (each state has the minimum of one transition) 
	 */
	a_table_len = (2 * num_transitions) + 1; 
	a_table.state = malloc(a_table_len * sizeof(unsigned short));
	a_table.is_accepted = malloc(a_table_len * sizeof(unsigned short));
	for(unsigned short i = 0; i < a_table_len; i++) {
		a_table.state[i] = -1;
		a_table.is_accepted[i] = false;
	} 
	t_table_len = 2 * num_transitions + 1;	// the + 1 here is for edgecase (prevents segfault if there are zero transitions defined)
	/* we're also overcounting here since we only need the num of unique state + input combos. 
	 * to avoid similar hassle as listed above, we assume worst case 
	 * (all combos specified are unique and only point to one new state)
	 */
	t_table.state = malloc(t_table_len * sizeof(unsigned short));
	t_table.input = malloc(t_table_len * sizeof(char));
	t_table.possible_states = malloc(t_table_len * sizeof(node*));
	t_table.str = malloc(t_table_len * sizeof(char*));
	for(unsigned short i = 0; i < t_table_len; i++) {
		t_table.state[i] = -1;
		t_table.input[i] = '\0';
		t_table.possible_states[i] = NULL;
		t_table.str[i] = '\0';
	}
}

/*
 *	Function to cleanup / deallocate memory used by data structures
 */
void free_data_structures() {
	free(a_table.state);
	free(a_table.is_accepted);
	free(t_table.state);
	free(t_table.input);
	for(int i = 0; i < t_table_len; i++) {	
		node *curr = t_table.possible_states[i];
		node* last;
		while(curr != NULL) { 
			last = curr;
			curr = curr->next;
			free(last);
		}
	}
	free(t_table.possible_states);
	node *curr = end_states;
	node *last;
	while(curr != NULL) {
		last = curr;
		curr = curr->next;
		free(last);
	}
	free(t_table.str);
}


int get_a_table_index(unsigned short state) {
	int i = 0;
	int t = 0;
	while(a_table.state[i] != -1 && a_table.state[i] != state) {
		t++;
		i = (state + t + (t * t)) % a_table_len;
	}
	return i;
}

int get_t_table_index(unsigned short state, char input) {
	unsigned int i = 0;
	int t = 0;
	while(t_table.state[i] != -1 && !(t_table.state[i] == state && t_table.input[i] == input)) {
		t++;
		i = (state + input + t + (t * t)) % t_table_len;
	}
	return i;
}

/*
 *	Returns 0 for normal add, returns 1 if duplicate was found (didn't add new entry)
 */
int add_possible_state(unsigned short i, unsigned short state) {
	node *curr = t_table.possible_states[i];
	if(curr == NULL) {
		t_table.possible_states[i] = malloc(sizeof(node));
		curr = t_table.possible_states[i];
	} else {
		while(curr->next != NULL) { 
			if(curr->val == state) { return 1; }	
			curr = curr->next; 
		}
		curr->next = malloc(sizeof(node));
		curr = curr->next;
	}
	curr->val = state;
	curr->next = NULL;
	return 0;
}

/*
 *	Takes in a line of the file and uses it to further initialize data structures.
 */
int init_line(char* line) {
	char cpy[strlen(line)];
	strcpy(cpy, line);
	char *spec = strtok(cpy, "\t");
	char *state = strtok(NULL, "\t");
	state[strcspn(state, "\r\n")] = '\0';
	unsigned short state_num = strtol(state, NULL, 10); 	// will be used later for data structures
	unsigned short i = get_a_table_index(state_num);
	// state spec logic
	if(strcmp(spec, "state") == 0) {
		a_table.state[i] = state_num;
		char *status = strtok(NULL, "");
		if(status != NULL && strstr(status, "accept") != NULL) {
			a_table.is_accepted[i] = true;
		}
	} 
	// transition spec logic
	else if (strcmp(spec, "transition") == 0) {
		char *input = strtok(NULL, "\t");
		char *new_state = strtok(NULL, "\t");
		new_state[strcspn(new_state, "\r\n")] = '\0';
		unsigned short new_state_num = strtol(new_state, NULL, 10);
		i = get_t_table_index(state_num, *input);
		t_table.state[i] = state_num;
		t_table.input[i] = *input;
		if(add_possible_state(i, new_state_num)) { log_error("duplicate transition defined. Ignoring..", line); }
	}
	return 0;
}

void add_end_state(unsigned short state) {
	node *curr = end_states;
	if(curr == NULL) {
		end_states = malloc(sizeof(node));
		curr = end_states;
	} else {
		while(curr->next != NULL) { 
			if(curr->val == state) { return; }	
			curr = curr->next; 
		}
		if(curr->val == state) { return; }
		curr->next = malloc(sizeof(node));
		curr = curr->next;
	}
	curr->val = state;	
	curr->next = NULL;
}

void simulate_transition(unsigned short state, char *input) {	
	unsigned short i = get_t_table_index(state, *input);
	unsigned short j = get_t_table_index(state, 'E');
	if(t_table.possible_states[i] == NULL && t_table.possible_states[j] == NULL) {
		// no possible states to transition to, terminate branch
		if (*input == '\0') { add_end_state(state);	} // only add end state if string was non-empty and reached null terminator.
		return;
	}

	// check for possible E-transitions
	node* curr = t_table.possible_states[j];
	while(curr != NULL) {
		// we determine if an E-loop exist by examing what the string was for the state we are about to go to in a E-transition.
		// if its the same as what the string is currently, then there's an E loop.
		t_table.str[j] = input;
		if(t_table.str[get_t_table_index(curr->val, 'E')] == input) { break; }
		if(*input == '\0') { add_end_state(state); }	// if there is an E-transition when input is empty, also add current state to end states
		simulate_transition(curr->val, input);	// pass in new state, same input since E skips reading input
		curr = curr->next;
	}
	if(*input == '\0') { return; }
	// simulate each possible new state (non-E) given current state and input
	curr = t_table.possible_states[i];
	while(curr != NULL) {
		t_table.str[i] = input;
		simulate_transition(curr->val, input + 1);
		curr = curr->next;
	
	}

}

void print_end_states() {
	node* curr = end_states;
	has_accept = false;
	while(curr != NULL) {
		if(a_table.is_accepted[get_a_table_index(curr->val)]) { 
			has_accept = true;
			break;
		}
		curr = curr->next;
	}
	if(has_accept) { printf("accept "); }
	else { printf("reject "); }
	curr = end_states;
	while(curr != NULL) {
		if(!has_accept || a_table.is_accepted[get_a_table_index(curr->val)]) { printf("%d ", curr->val); }
		curr = curr->next;
	}
	printf("\n");
}

int main(int argc, char *argv[]) {
	
	char *str;
	num_args = argc;
	if(argc < 2) { return log_error("invalid number of arguments. Please specify as <file_name> <string>", NULL); }
	if(argc == 2) {
		// can have empty string
		str = malloc(sizeof(char));
		*str = '\0';
	} else {
		str = argv[2];
		// validate user string
		for(char *i = argv[2]; *i != '\0'; i++) {	
			if(!((*i >= 48 && *i <= 57) || *i == 69 || (*i >= 97 && *i <= 122))) {
				return log_error("character in string not recognized by language.", NULL);
			}
		}
	}
		
	// validate file exists
	FILE *fptr;
	fptr = fopen(argv[1], "r");
	if(fptr == NULL) { return log_error("invalid file name. Please specify as <file_name> <string>", NULL); }
	char line[64];
	
	// validate file lines format
	while(fgets(line, 64, fptr)) {
		line[strcspn(line, "\r\n")] = '\0';
		if(validate_line(line)) {
			fclose(fptr);
			return 1;
		}
	}
	if(start_state < 0) { return log_error("no start state specified. Please specify a start state.", NULL); }
	init();
	rewind(fptr);
	unsigned short error = 0;
	while(!error && fgets(line, 64, fptr)) {
		line[strcspn(line, "\r\n")] = '\0';
		if(init_line(line)) {
			error = 1;
		}
	}
	
	fclose(fptr);
	
	if(!error) {
		simulate_transition(start_state, str);
	    	print_end_states();	
	}

	if(argc == 2) { free(str); }
	free_data_structures();
	return error;
}
