#include <stdio.h>
#include <stdlib.h>
#include <semaphore.h>
#include <sys/shm.h>
#include <sys/ipc.h>
#include <unistd.h>

//Global variable to store the number of processes
int num_p;

//Struct for implementing shared memory with semaphores
typedef struct data{
    sem_t seats,            //Implement monitor system for number of processes (N - 1 processes allowed to run at a time)
    forks[100];             //Semaphores (forks) to implement IPC between adjacent processes
}SharedData;

SharedData *shared_data;    //Variable for shared memory

//Display eating philosopher
void eat(int n){
    printf("\nPhilosopher %d is eating.\n",n);
    return;
}

//Solution
void procedure(void *p){
    //Get number of philosopher
    int p_num = *(int *)p;
    printf("Philosopher %d is hungry\n", p_num);
    sleep(2);                                   //Pause process to allow other processes a chance to be executed

    //Check if there is space for a new process to be executed
    sem_wait(&shared_data->seats);
    //Wait for left fork to be available
    sem_wait(&shared_data->forks[p_num]);
    //Left fork successfully picked and locked

    //Wait for right fork to be available
    sem_wait(&shared_data->forks[(p_num+1)%num_p]);
    //Right fork succesfully picked and locked; time to eat
    eat(p_num);
    sleep(2);                                       //Pause process to allow other processes a chance to be executed

    //Clean and drop right fork
    sem_post(&shared_data->forks[(p_num+1)%num_p]);
    //Clean and drop left fork
    sem_post(&shared_data->forks[p_num]);
    //Create space for another process to be executed. (Leave the room)
    sem_post(&shared_data->seats);
    printf("Process %d is now thinking\n",p_num);
    //Terminate process
    exit(0);        
}

int main(){
    int i, shmid;
    printf("Please enter number of processes: ");
    scanf("%d",&num_p);
    printf("\n");
    int n[num_p];                       //Variable used to assign each process a number as an id
    printf("We will have %d processes\n",num_p);

    //Create and allocate shared memory segment
    shmid = shmget(IPC_PRIVATE, sizeof(SharedData), IPC_CREAT | 0666);
    if(shmid< 0){
        printf("Shared memory bugged\n");       //perror()
        exit(1);
    }

    //Attach shared memory to the global variable
    shared_data = (SharedData *)shmat(shmid, NULL, 0);

    //Initialize the semaphores and assign the process id's for n[num_p]
    sem_init(&shared_data->seats, 1, num_p -1);
    for(i = 0; i< num_p; i++){
        sem_init(&shared_data->forks[i],1,1);
        n[i] = i;
    }

    //Create processes and run the procedure
    for(i = 0;i < num_p; i++){
        if(fork() == 0){        //Only execute in child process so the specified number of processes can be used. 
            procedure((void *)&n[i]);
        }
    }
    for(i =0; i < num_p;i++){
        wait(NULL);             //Wait for all children to complete execution
    }
    
    //Terminate semaphores
    for(i = 0; i< num_p; i++){
        sem_destroy(&shared_data->forks[i]);
    }
    sem_destroy(&shared_data->seats);
    //Deallocate memory
    shmdt(&shared_data);
    shmctl(shmid, IPC_RMID, NULL);
    return 0;
}
