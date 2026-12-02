#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/wait.h>
#include <sys/resource.h>


// limit how many processes we can have
void limit_fork(rlim_t max_procs)
{
    struct rlimit rl;
    if (getrlimit(RLIMIT_NPROC, &rl))
    {
        perror("getrlimit");
        exit(-1);
    }
    rl.rlim_cur = max_procs;
    if (setrlimit(RLIMIT_NPROC, &rl))
    {
        perror("setrlimit");
        exit(-1);
    }
}



int main(int argc, char *argv[]){
    limit_fork(50);
    

     // check that we got the file and max processes
    if(argc != 3){
        printf("error wrong amount of arguments provided\n");
        return 1;

    }

    
    // convert the argument to a number and check it
    char *end;
    int max = strtol(argv[2], &end, 10);
    if(end ==  argv[2] || *end != '\0' || max < 1){
        printf("invalid number of processes\n");
        return 1;
     }


    // open the file so we can read it
    FILE *fp = fopen(argv[1], "r");
    if(fp == NULL){
        perror("fopen");
        return 1;
     }
    char *line = NULL;
    size_t cap = 0;
    int linenum = 0;
    int running = 0;    
    
 
   
    // read one line at a time    
    while(getline(&line, &cap, fp) != -1){
        linenum++;
        
        char *name = NULL;
        char *url = NULL;
        char *secs = NULL;


        // remove the newline at the end
        char *endline = strchr(line, '\n');
         if(endline != NULL) {
                *endline = '\0';
         }


        // get the file name from the first part of the line
        name = line;
        char *space = strchr(name, ' ');
        if(space  == NULL){
            continue;
        }
      *space = '\0';
        

        // next part is the url
        url = space + 1;
        space = strchr(url, ' ');

        
        // if  another part remains use it for the time limit
        if(space != NULL){
            *space = '\0';
            secs = space + 1;

        }


        // wait for one child if we hit the max
        if (running == max) {
             wait(NULL);
             running--;
        }
        

        // make a child to run curl
        pid_t pid = fork();

        if(pid < 0){
            perror("fork");
            break;
        }

        if(pid == 0){
            
            // run curl with the time limit if one was given 
            if(secs != NULL){
            char *args[] = {"curl", "-m", secs, "-o", name, "-s", url, NULL};
            execvp("curl", args);
        } else {
            char *args[] = {"curl", "-o", name, "-s", url, NULL};
            execvp("curl", args);
            
        }

        perror("execvp");
        free(line);
        fclose(fp);
        exit(1);
            
        }

        // parent keeps track of the children starte
        running++;
        printf("process %d processing line #%d\n", pid, linenum);
    }
        
     // wait for the rest of the children to finish
     while (wait(NULL) > 0) {
     }

     free(line);
     fclose(fp);
    

    


    return 0;
    


}
