//Areebah Khandaker
/*Project Description: The goal of this project is to create a command line interpreter that executes commands based off of user input. I implemented custom parallel
command execution and redirection operations along with ensuring the shell's capability to run built in commands as well. Other abilities of this shell are the ability
for it to execute based off of a custom find path function.*/
#include <stdio.h> //print, getline, fflush
#include <stdlib.h> //exit, malloc, free
#include <string.h> //strcmp, strsep, strlen, strdup
#include <unistd.h> //fork, execv, access, chdir
#include <sys/wait.h> //waitpid
#include <fcntl.h> //for file opening using flags
#define SIZE 1000

void error_msg(){
    char error_message[30] = "An error has occurred\n";
    write(STDERR_FILENO, error_message, strlen(error_message)); 
    fflush(stdout);
}

//looks for file path
char *find_path(char *command, char *path) { 
    char *fullpath = malloc(SIZE);
    if (fullpath == NULL) {
        return NULL;
    } 
    char *path_parts = strsep(&path, ":");
    while (path_parts != NULL) {
        snprintf(fullpath, SIZE, "%s/%s", path_parts, command); //constructs a buffer for the full path

        if (access(fullpath, X_OK) == 0) {//check if it exists 
            return fullpath;
        }
        path_parts = strsep(&path, ":"); //else, get next path part using : as delimiter
    }
    free(fullpath);
    return NULL; //if path not found return NULL, which will raise an error 
}

int main(int argc, char *argv[]) {
    if (argc > 1) { //check if rush> prints with default args
        error_msg();
        exit(1); 
    }
    char *rush="rush> ";
    char *path = malloc(SIZE);
    strcpy(path, "/bin");
    
    char *input = NULL; //initialize input buffer
    size_t input_size = 0; //store buffer size
    start_while://so code
    while (1) {
        printf("%s", rush);
        fflush(stdout);
        ssize_t line_length = getline(&input, &input_size, stdin); //getline() to reads the user input
        if (line_length == -1) {
            error_msg();
            continue; 
        } 
        else if (line_length > 256) {
            error_msg();
            continue; 
        } 
        if (input[line_length - 1] == '\n') {//make sure it doesn't go to newline and with null instead 
            input[line_length - 1] = '\0';
        } 
        if (input[0] == '\0'){ //restarts loop if there is white space 
            continue;
        }
        else{ //looks for all type of white space in entire input and if no empty or tabs found, then break loop and go forward in program
            for(int input_idx=0; input[input_idx]<strlen(input); input_idx++){
                if(input[input_idx]!=' '&& input[input_idx]!='\t'){
                    break;
                }
                else{
                    goto start_while;
                }
            }
        }
        char *commands[100];//to read singular commands
        char *parallel_commands[SIZE];//splitting commands into each singular command
        char *input_copy = strdup(input); //copy input bc was getting errors for some reason using input itself later 
        char *token, *para_token; //tokens for both arrays of commands
        int k = 0; //parsing both command arrays
        int redirect_idx = -1, file_idx = -1; //default value for redirection and file ops so that if we don't find it, it can return as error 
        char file_name[SIZE] = "";  

        //Parallel commands
        while ((para_token = strsep(&input_copy, "&")) != NULL) { //ampersand delimiter
            while (*para_token == ' ') { //dont store anything in the parallel command token if it encounters whitespace
                para_token++;
            }
            if (strlen(para_token) > 0) { //ensures its not empty string as thats still a valid input 
                parallel_commands[k++] = strdup(para_token);
            }
        }
        parallel_commands[k] = NULL;
        free(input_copy);
        int general_idx = 0;
        int pid[SIZE];
        while (general_idx < k) {
            char *commands_copy = strdup(parallel_commands[general_idx]); 
            int i = 0; 
            while ((token = strsep(&commands_copy, " ")) != NULL) { //separate parallel commands into each individual command iteratively 
                if (strlen(token) > 0) {
                    commands[i] = strdup(token);
                    if (strcmp(token, ">") == 0 && redirect_idx == -1) { //checks for redirection file operations
                        redirect_idx = i;
                        file_idx = i + 1;
                    }
                    i++;
                }
            }
            commands[i] = NULL;
            free(commands_copy);

            //built in commands
            if (strcmp(commands[0], "exit") == 0) {
                if (commands[1] != NULL) { //ensure trying to exit with just one command else error
                    error_msg();
                    goto cleanup;
                } 
                else {
                    free(input); //ensure memory allocated is then freed
                    free(path);
                    exit(0);
                }
            } 
            else if (strcmp(commands[0], "cd") == 0) {
                if (commands[1] != NULL && commands[2] == NULL) { //only allowed one argument for changing directories after cd 
                    if (chdir(commands[1]) == -1) { //cannot change directory
                        error_msg();
                    }
                } 
                else {
                    error_msg();
                }
                goto cleanup;
            } 
            else if (strcmp(commands[0], "path") == 0) {
                if (commands[1] == NULL) {
                    strcpy(path, "");
                } 
                else {
                    char new_path[SIZE] = "";
                    for (int idx = 1; commands[idx] != NULL; idx++) { //creates a new path using : as delimiter to store overwrite prev path 
                        strcat(new_path, commands[idx]);
                        if (commands[idx + 1] != NULL) {
                            strcat(new_path, ":");
                        }
                    }
                    strcpy(path, new_path); 
                }
                goto cleanup;
            }
            
            //redirection 
            if (redirect_idx != -1 && commands[redirect_idx + 1] == NULL) { //if nothing after > symbol then raise error
                error_msg();
                goto cleanup;
            }
            if(redirect_idx!=-1){
            /*checking if theres only one argument past the ">" operator
            and if it is the same as the first instance of ">" bc they should be 
            right next to each other*/ 
                if(strcmp(commands[file_idx], ">")==0 || commands[file_idx+1]!=NULL){
                    error_msg();
                    goto cleanup;
                }
                if(commands[redirect_idx+1]==NULL){
                    error_msg();
                    goto cleanup;
                }
                //check if only one redirect symbol in general, not just next to each other
                for(int j=0; j<i; j++){
                    if (j!=redirect_idx && strcmp(commands[j], ">")==0){
                        if(strcmp(commands[j], commands[redirect_idx])==0){
                            error_msg();
                            goto cleanup;
                        }
                    }
                }
            }
            while(redirect_idx!=-1){
            //checking if there is only one argument (filename) and then null charcter
                if(commands[redirect_idx+1]!=NULL && commands[redirect_idx+2]==NULL){
                    strcpy(file_name, commands[redirect_idx+1]);
                }
                commands[redirect_idx] = NULL;
                break;
            }
            
            //file ops
            int file = -1;
            if (redirect_idx != -1) {
                file = open(file_name, O_WRONLY | O_CREAT | O_TRUNC, 0644);
                if (file == -1) {
                    error_msg();
                    goto cleanup; //restart shell while freeing commands and parallel commands
                }
            }

            //executing all commands and processes 
            pid[general_idx] = fork();
            if (pid[general_idx] == 0) { //in child process
                if (redirect_idx != -1) { //Redirects if it was found in command 
                    if (dup2(file, STDOUT_FILENO) == -1) {//whatever was going to be written to command line is now written to file
                        error_msg();
                        close(file);
                    }
                }
                char *path_copy = malloc(strlen(path) + 1);
                strcpy(path_copy, path);
                char *command_path = find_path(commands[0], path_copy);//find the full path 
                free(path_copy);
                if (command_path == NULL) { //exit child process
                    error_msg();
                    exit(EXIT_FAILURE);
                }
                if (execv(command_path, commands) == -1) {
                    error_msg();
                    free(command_path);
                    exit(EXIT_FAILURE);//exit child process
                }
                free(command_path);
            } 
            else if (pid[general_idx] < 0) {//could not start child process
                error_msg();
            } 
            cleanup: //free commands so that next iteration index resets for next parallel command if it exists 
            for (int j = 0; j < i; j++) {
                free(commands[j]);
            }
            general_idx++; //go to next index of parallel commands      
        } 
        for (int check_pid = 0; check_pid < k; check_pid++) {//for parallel processes, wait for all to finish as in the above code, it starts them 
            if(pid[check_pid>0]){
                waitpid(pid[check_pid], NULL, 0);
            }
            free(parallel_commands[check_pid]);//free all of the parallel commands for memory efficiency
        }
    } //free everything that stays static throughought the while loop
    free(input);
    free(path);
    return 0;
}
