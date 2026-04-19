#include <stdio.h>
#include <unistd.h>
#include <signal.h>
#include <string.h>
#include <stdlib.h>
#include <fcntl.h>
#include <sys/mman.h>
#include <sys/wait.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <time.h>
#define MATRIX_DIMENSION_XY 10

//SEARCH FOR TODO
//************************************************************************************************************************
// sets one element of the matrix
void set_matrix_elem(float *M,int x,int y,float f)
{
    M[x + y*MATRIX_DIMENSION_XY] = f;
}
//************************************************************************************************************************
// lets see it both are the same
int quadratic_matrix_compare(float *A,float *B)
{
for(int a = 0;a<MATRIX_DIMENSION_XY;a++)
    for(int b = 0;b<MATRIX_DIMENSION_XY;b++)
       if(A[a +b * MATRIX_DIMENSION_XY]!=B[a +b * MATRIX_DIMENSION_XY]) 
        return 0;
   
return 1;
}
//************************************************************************************************************************
//print a matrix
void quadratic_matrix_print(float *C)
{
    printf("\n");
for(int a = 0;a<MATRIX_DIMENSION_XY;a++)
    {
    printf("\n");
    for(int b = 0;b<MATRIX_DIMENSION_XY;b++)
        printf("%.2f,",C[a + b* MATRIX_DIMENSION_XY]);
    }
printf("\n");
}
//************************************************************************************************************************
// multiply two matrices
void quadratic_matrix_multiplication(float *A, float *B, float *C)
{
	//nullify the result matrix first
for(int a = 0;a<MATRIX_DIMENSION_XY;a++)
    for(int b = 0;b<MATRIX_DIMENSION_XY;b++)
        C[a + b*MATRIX_DIMENSION_XY] = 0.0;
//multiply
for(int a = 0;a<MATRIX_DIMENSION_XY;a++) // over all cols a
    for(int b = 0;b<MATRIX_DIMENSION_XY;b++) // over all rows b
        for(int c = 0;c<MATRIX_DIMENSION_XY;c++) // over all rows/cols left
            {
                C[a + b*MATRIX_DIMENSION_XY] += A[c + b*MATRIX_DIMENSION_XY] * B[a + c*MATRIX_DIMENSION_XY]; 
            }
}

void quadratic_matrix_multiplication_parallel(int par_id, int par_count, float *A, float *B, float *C)
{   
    int split = MATRIX_DIMENSION_XY/par_count;
    int start = par_id *split;
    int end = start + split;

    if(par_id == par_count - 1)
    {
        end = MATRIX_DIMENSION_XY;
    }

    //nullify the result matrix first   
    for(int a = 0;a<MATRIX_DIMENSION_XY;a++)
        for(int b = start;b<end;b++)
            C[a + b*MATRIX_DIMENSION_XY] = 0.0;
    //multiply
    for(int a = 0;a<MATRIX_DIMENSION_XY;a++) // over all cols a
        for(int b = start;b<end;b++)
            for(int c = 0;c<MATRIX_DIMENSION_XY;c++) // over all rows/cols left
                {
                    C[a + b*MATRIX_DIMENSION_XY] += A[c + b*MATRIX_DIMENSION_XY] * B[a + c*MATRIX_DIMENSION_XY]; 
                }
}
//************************************************************************************************************************
void synch(int par_id,int par_count,int *ready)
{
//TODO: synch algorithm. make sure, ALL processes get stuck here until all ARE here
    
    int synched = 0;
    int id = ready[par_count] + 1; 
    ready[par_id] = id;

    while(1)
    {
        synched = 1;   
        int i = 0; 
        while(i < par_count)
        {
            if(ready[i] < id)
            {
                synched = 0;
                break;
            }
            i++;
        }
        if(synched == 1)
        {
            ready[par_count] = id;
            break;
        }
    }
    
}

//************************ef************************************************************************************************
int main(int argc, char *argv[])
{
int par_id = 0; // the parallel ID of this process
int par_count = 1; // the amount of processes
float *A,*B,*C; //matrices A,B and C
int *ready; //needed for synch
clock_t stop, start;

if(argc!=3){printf("no shared\n");}
else
    {
    par_id= atoi(argv[1]);
    par_count= atoi(argv[2]);
   // strcpy(shared_mem_matrix,argv[3]);
    }
if(par_count==1){printf("only one process\n");}

int fd[4];
if(par_id==0)
    {
    //TODO: init the shared memory for A,B,C, ready. shm_open with C_CREAT here! then ftruncate! then mmap
    fd[0] = shm_open("matrixA", O_CREAT | O_RDWR, 0600);
    fd[1] = shm_open("matrixB", O_CREAT | O_RDWR, 0600);
    fd[2] = shm_open("matrixC", O_CREAT | O_RDWR, 0600);
    fd[3] = shm_open("synch", O_CREAT | O_RDWR, 0600);

    ftruncate(fd[0], sizeof(float)*100);
    ftruncate(fd[1], sizeof(float)*100);
    ftruncate(fd[2], sizeof(float)*100);
    ftruncate(fd[3], sizeof(float)*100);

    A = (float*)mmap(0, sizeof(float)*100, PROT_READ | PROT_WRITE, MAP_SHARED, fd[0], 0);
    B = (float*)mmap(0, sizeof(float)*100, PROT_READ | PROT_WRITE, MAP_SHARED, fd[1], 0);
    C = (float*)mmap(0, sizeof(float)*100, PROT_READ | PROT_WRITE, MAP_SHARED, fd[2], 0);
    ready = (int*)mmap(0, sizeof(int)*(par_count+1), PROT_READ | PROT_WRITE, MAP_SHARED, fd[3], 0);

    for (int i = 0; i <= par_count; i++)
    {
        ready[i] = 0;
    }
    }
else
    {
	//TODO: init the shared memory for A,B,C, ready. shm_open withOUT C_CREAT here! NO ftruncate! but yes to mmap
    sleep(2); //needed for initalizing synch
    fd[0] = shm_open("matrixA", O_RDWR, 0600);
    fd[1] = shm_open("matrixB", O_RDWR, 0600);
    fd[2] = shm_open("matrixC", O_RDWR, 0600);
    fd[3] = shm_open("synch", O_RDWR, 0600);

    A = (float*)mmap(0, sizeof(float)*100, PROT_READ | PROT_WRITE, MAP_SHARED, fd[0], 0);
    B = (float*)mmap(0, sizeof(float)*100, PROT_READ | PROT_WRITE, MAP_SHARED, fd[1], 0);
    C = (float*)mmap(0, sizeof(float)*100, PROT_READ | PROT_WRITE, MAP_SHARED, fd[2], 0);
    ready = (int*)mmap(0, sizeof(int)*(par_count+1), PROT_READ | PROT_WRITE, MAP_SHARED, fd[3], 0);
    ready[par_id] = 0;
    }

synch(par_id,par_count,ready);

if(par_id==0)
{
	//TODO: initialize the matrices A and B
    for(int x = 0; x < 100; x++)
    {
        for(int y = 0; y < 100; y++)
        {
            set_matrix_elem(A, x, y, 2);
            set_matrix_elem(B, x, y, 5);
        }
    }
    start = clock();
}

synch(par_id,par_count,ready);

quadratic_matrix_multiplication_parallel(par_id, par_count, A, B, C);

synch(par_id,par_count,ready);

if(par_id==0)
{
    stop = clock();
    double t_taken = ((double)(stop - start))/CLOCKS_PER_SEC;
    printf("\ntime taken for multiplication; %f", t_taken);

    //quadratic_matrix_print(A);
    //quadratic_matrix_print(B);
    quadratic_matrix_print(C);
    
    fflush(0);
}
synch(par_id, par_count, ready);

if(par_id==0)
{
    //lets test the result:
    float M[MATRIX_DIMENSION_XY * MATRIX_DIMENSION_XY];
    quadratic_matrix_multiplication(A, B, M);
    if (quadratic_matrix_compare(C, M))
    {
        printf("full points!\n");
        fflush(0);
    }
    else
    {
        printf("buuug!\n");
        fflush(0);
    }
}

close(fd[0]);
close(fd[1]);
close(fd[2]);
close(fd[3]);
shm_unlink("matrixA");
shm_unlink("matrixB");
shm_unlink("matrixC");
shm_unlink("synch");

munmap(&A, sizeof(float)*100);
munmap(&B, sizeof(float)*100);
munmap(&C, sizeof(float)*100);
munmap(&ready, sizeof(int)*(par_count+1));

return 0;    
}