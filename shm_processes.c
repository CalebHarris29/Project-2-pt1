#include  <stdio.h>
#include  <stdlib.h>
#include  <sys/types.h>
#include  <sys/ipc.h>
#include  <sys/shm.h>
#include <unistd.h>
#include <sys/wait.h>
#include <semaphore.h>
#include <fcntl.h>
#include <sys/stat.h>
#include <time.h>


int  main(int  argc, char *argv[])
{
     int    ShmID;
     int    *BankAccount;
     sem_t  *mutex;
     pid_t  pid;    


     ShmID = shmget(IPC_PRIVATE, sizeof(int), IPC_CREAT | 0666);
     if (ShmID < 0) {
          perror("shmget");
          exit(1);

     }

     BankAccount = (int *)shmat(ShmID, NULL, 0);
     if (BankAccount == (void *)-1) {
        perror("shmat");
        exit(1);
     }

     *BankAccount = 0;

     sem_unlink("bank_sem");   // remove any stale one from previous runs
    mutex = sem_open("bank_sem", O_CREAT, 0644, 1);
    if (mutex == SEM_FAILED) {
        perror("sem_open");
        shmdt((void *)BankAccount);
        shmctl(ShmID, IPC_RMID, NULL);
        exit(1);
    }

    pid = fork();
    if (pid < 0 ) {
        perror("fork");
        exit(1);
    }

    srand(time(NULL) ^ getpid());

    if (pid > 0 ) {

       int localBalance;

       while (1) { 
           sleep(rand() % 6);
           printf("Dear Old Dad: Attempting to Check Balance\n");
           int r = rand();
           if (r % 2 ==0) {
            sem_wait(mutex);
            localBalance = *BankAccount;

            if (localBalance < 100) {
              int amount = rand() % 101;
              if (amount % 2 == 0){
                localBalance += amount;
                *BankAccount = localBalance;
                printf("Dear Old Dad: Deposits $%d / Balance = $%d\n",
                        amount, localBalance);
              } else {
                printf("Dear Old Dad: Doesn't have any money to give\n");
              }
            } else {
                printf("Dear Old Dad: Thinks Student has enough cash($%d) \n",
                        localBalance);
            }

            sem_post(mutex);

            } else {
                /* Odd: just check last balance */
                sem_wait(mutex);
                localBalance = *BankAccount;
                printf("Dear Old Dad: Last Checking Balance = $%d\n",
                       localBalance);
                sem_post(mutex);
            }
        }

    } else {
        /*************** Child: Poor Student ***************/
        int localBalance;

        while (1) {
            sleep(rand() % 6);   // 0–5 seconds
            printf("Poor Student: Attempting to Check Balance\n");

            int r = rand();

            if (r % 2 == 0) {
                /* Even: attempt to withdraw */

                sem_wait(mutex);
                localBalance = *BankAccount;

                int need = rand() % 51;  // 0–50
                printf("Poor Student needs $%d\n", need);

                if (need <= localBalance) {
                    localBalance -= need;
                    *BankAccount = localBalance;
                    printf("Poor Student: Withdraws $%d / Balance = $%d\n",
                           need, localBalance);
                } else {
                    printf("Poor Student: Not Enough Cash ($%d)\n",
                           localBalance);
                }
                sem_post(mutex);

            } else {
                /* Odd: just check last balance */
                sem_wait(mutex);
                localBalance = *BankAccount;
                printf("Poor Student: Last Checking Balance = $%d\n",
                       localBalance);
                sem_post(mutex);
            }
        }
    }

    /* These lines are never reached with the infinite loops,
       but show proper cleanup if you later add a termination condition. */

    shmdt((void *)BankAccount);
    shmctl(ShmID, IPC_RMID, NULL);
    sem_close(mutex);
    sem_unlink("bank_sem");

    return 0;
}



     