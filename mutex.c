/* Задание 3. Исправление: счётчик защищён мьютексом */
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>

#define ITERATIONS 1000000

static int counter = 0;                      /* общая переменная */
static pthread_mutex_t m = PTHREAD_MUTEX_INITIALIZER;

static void *worker(void *arg)
{
    (void)arg;
    for (int i = 0; i < ITERATIONS; i++) {
        pthread_mutex_lock(&m);
        counter++;
        pthread_mutex_unlock(&m);
    }
    return NULL;
}

int main(void)
{
    pthread_t t1, t2;

    if (pthread_create(&t1, NULL, worker, NULL) != 0 ||
        pthread_create(&t2, NULL, worker, NULL) != 0) {
        fprintf(stderr, "не удалось создать поток\n");
        return EXIT_FAILURE;
    }
    pthread_join(t1, NULL);
    pthread_join(t2, NULL);

    printf("ожидалось %d, получено %d, потеряно %d\n",
           2 * ITERATIONS, counter, 2 * ITERATIONS - counter);
    return 0;
}
