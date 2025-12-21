#include <stdio.h>
#include <pthread.h>
#include <unistd.h>
#include <malloc.h>

int K = 1000;
int N = 10;
int Sum = 0;
pthread_mutex_t* pMutex = NULL;

void* ThreadFunction(void* arg)
{
    int i = *(int*)arg;
    free(arg);
    arg = NULL;
    pthread_t tid = pthread_self();
    printf("ThreadID: %d, Param: %d\n", (int)tid, i);
    usleep(1000000);

    for (int j = i * K / N + 1; j <= (i + 1) * K / N;j++)
    {
        pthread_mutex_lock(pMutex);
        Sum += j;
        pthread_mutex_unlock(pMutex);
    }

    return NULL;
}

int main()
{
    pMutex = (pthread_mutex_t*)calloc(1, sizeof(pthread_mutex_t));
    pthread_mutex_init(pMutex, NULL);

    pthread_t* tids = (pthread_t*)calloc(N, sizeof(pthread_t));
    for (int i = 0;i < N;i++)
    {
        int* arg = (int*)calloc(1, sizeof(int));
        *arg = i;
        pthread_create(&tids[i], NULL, ThreadFunction, arg);
    }

    for (int i = 0;i < N;i++)
    {
        // chờ thread kết thúc
        pthread_join(tids[i], NULL);
    }
    free(tids);
    tids = NULL;
    pthread_mutex_destroy(pMutex);
    free(pMutex);
    pMutex = NULL;

    printf("Sum: %d\n", Sum);
}