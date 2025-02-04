#include <stdlib.h>
#include <stdio.h>
#include <time.h>
#include <string.h>

/*
our method for randomly inserting the words we passed as arguments
*/
void insert_words(char **table, int size, int argc, char *argv[]) {
    
    int directions[4] = {0, 1, 2, 3}; //array of directions
        //0 = diagonal down
        //1 = rightward
        //2 = downward
        //3 = diagonal up

    srand(time(NULL));
    
    //loop through all our words we passed as args
    for (int i = 2; i < argc; i++) {
        char *word = argv[i]; //get word
        int wordlength = strlen(word); //get length of word for size checking
        if (wordlength > size) {   //word too big
            printf("%s is too long to fit in the word search\n", word);
            continue; //couldn't insert, so move to next word
        }
        
        int placed = 0; //flag to check if word is successfully placed. 0 = NOT placed; 1 = placed

        for (int attempt = 0; attempt < size * size && !placed; attempt++) {
            int x = rand() % size;
            int y = rand() % size; //randomize our insertion position on the grid
            
            for (int d = 0; d < 4 && !placed; d++) {    //try placing in all directions if not yet placed
                int dx = 0, dy = 0; //flag ints to determine if our x and y values will move. Used for directions

                switch (directions[d]) { //set our flag x and y direction flags
                    case 0: dx = 1; dy = 1; break; //diagonal down
                    case 1: dx = 1; dy = 0; break; //rigthward
                    case 2: dx = 0; dy = 1; break; //downward
                    case 3: dx = 1; dy = -1; break; //diagonal up
                }
                
                //x and y coords for the last letter of our word
                //we multiply the wordlength by the value of our dx or dy to ensure we are
                //end up in the correct place.
                int end_x = x + dx * (wordlength - 1), end_y = y + dy * (wordlength - 1);
                
                if (end_x < 0 || end_x >= size || end_y < 0 || end_y >= size) continue; //check if this attempt goes out of bounds. 
                
                int can_place = 1; //yipieee! flag that we can place this word :3
                for (int j = 0; j < wordlength; j++) {  //iterate through our word

                    //if position not empty (theres a letter there already) AND letter is not same as current char in word,
                    //then we cannot place
                    if ((table[y + j * dy][x + j * dx] != '\0' && table[y + j * dy][x + j * dx] != word[j])) {
                        can_place = 0;
                        break;
                    }
                }
                
                //place our word!
                if (can_place) {
                    for (int j = 0; j < wordlength; j++)
                        table[y + j * dy][x + j * dx] = word[j]; //insert word at calculated position
                    placed = 1;
                    printf("Placed: %s at (%d, %d) in direction %d\n", word, x, y, directions[d]);
                }
            }
        }
        
        if (!placed) printf("Could not place word: %s\n", word);
    }
}

/*
fills rest of the table with random letters.
Does not replace already placed letters
*/
void populate_table(char **table, int size) 
{
    int i, j;

    for (j = 0; j < size; j++) {
        for (i = 0; i < size; i++) {
            if (table[j][i] == '.'){
                table[j][i] = 'a' + rand() % 26;
            }
        }
    }
    printf("Word Search Puzzle to Solve!: \n");
        for (int j = 0; j < size; j++) {
            for (int i = 0; i < size; i++) {
                printf("%c ", table[j][i]);
            }
            printf("\n");
    }
    printf("\n");
}

/*
prints our answer key
*/ 
void show_answer_key(char **table, int size) 
{
    int i, j;

    for (j = 0; j < size; j++) {
        for (i = 0; i < size; i++) {
            if (table[j][i] == '\0'){   //check if empty character
                table[j][i] = '.';
            }
        }
    }
    printf("Answer Key: \n");
        for (int j = 0; j < size; j++) {
            for (int i = 0; i < size; i++) {
                printf("%c ", table[j][i]);
            }
        printf("\n");
    }
    printf("\n");
}

int main(int argc, char*argv[]){

    //check arg count/usage
    if (argc < 2) { //only arg is the name of this script -> print usage
        printf("Usage: %s Input the <size> then the <words..>\n", argv[0]);
        return 1;
    }

    if (argc < 3) { //only passed 2 args: script name and size -- invalid usage
        printf("Invalid usage. Please provide at least one word as an argument.\n");
        printf("Usage: %s Input the <size> then the <words..>\n", argv[0]);
        return 1;
    }

    //size represents the length of one side of our 2D array of words
    int size = atoi(argv[1]);

    //check if size of our 2D array between 2 and 20
    if (size <= 1 || size > 20) {
        printf("Invalid size: %d. Size argument must be between 2 and 20.\n", size);
        return 1;
    }

    // allocates memory dynamically for the table then fills it with blank spaces / null characters
    char **table = malloc(size * sizeof(char *));   //create array of pointers
    for (int i = 0; i < size; i++) {    
        table[i] = malloc(size * sizeof(char)); //each row gets a malloc(size * sizeof(char)) mem allocation
        memset(table[i], '\0', size * sizeof(char)); //fill each row with null characters
    }

    srand(time(NULL));  //seed our random generator
    
    //randomly insert our words into our table
    insert_words(table, size, argc, argv);
    
    //print our table, which only contains the words we passed as arguments at this point
    show_answer_key(table, size);

    //fill the rest of the table with random letters and print it
    populate_table(table, size);

    //prevent memory leaks and frees the memory allocated for the table
    for (int i = 0; i < size; i++) {
        free(table[i]);
    }
    free(table);

    return 0;
}