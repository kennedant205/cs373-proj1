# cs373-proj1
NFA Specification Program:

# Overview
This program constructs an non-deterministic finite automata (NFA) based on file input and tests a user specified string against it. The program is invoked as follows:\
`./kennedy_p1 <file_name.txt> <user_string>`\
*Note that the user does not have to specify a user_string. If not specified, the program will test using the empty string.*

# Input
The file read in should be in .txt format and be tab delimited. The program has checks to validate whether the file is readable or not. In the file should be specifications for different states and transitions which are used to construct the NFA.
The file accepts the following formats:\
`state  <state_num>  <start/accept>`, where start/accept is any combination of start and accept specifications (including neither specified)\
`transition <state_num>  <input_char>  <new_state_num>`\
*Note: if a state is not a start or accept state, it does not have to be specified using `state`. Instead, you can just defined its transitions.*

The language used by the NFAdoes not recognize all characters. Instead it only recognizes the following:\
- [a,z]\
- [0,9]\
The user string and transition specifcations must only use these characters. Any deviation will result in the program teminating.\
*Note: transitions may also use E. In this context, we use it to represent lambda/epsilon transition (skip reading the string and move to next state)*

# Output
The program outputs whether the string was accepted or rejected. For either, it will list the possible states ended in.\
e.g. `accept 1 2 3`, `reject 1 4`

*Note: it is possible for the output to simply be `reject` with no states included. This happens if all branches taken were terminated, either due to an E-loop being detected or no defined transition for the given character.*
