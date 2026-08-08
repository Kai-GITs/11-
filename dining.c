#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include <unistd.h>
#include <stdbool.h>
#include <time.h>

volatile bool running = true;
int num_philosophers;
pthread_mutex_t *forks;
int *eat_counts;

void *philosopher(void *arg) {
    int id = *((int *)arg);
    int left_fork = id;
    int right_fork = (id + 1) % num_philosophers;
    unsigned int seed = time(NULL) + id;

    while (running) {
        // Thinking
        printf("[Filsuf %d] Thinking...\n", id);
        int think_time = rand_r(&seed) % 3 + 1;
        for (int i = 0; i < think_time && running; i++) {
            sleep(1);
        }

        if (!running) break;

        // Mencoba makan
        printf("[Filsuf %d] Menunggu...\n", id);

        // Asymmetric pick untuk menghindari deadlock
        // Filsuf genap mengambil garpu kiri dulu, lalu kanan
        // Filsuf ganjil mengambil garpu kanan dulu, lalu kiri
        if (id % 2 == 0) {
            pthread_mutex_lock(&forks[left_fork]);
            pthread_mutex_lock(&forks[right_fork]);
        } else {
            pthread_mutex_lock(&forks[right_fork]);
            pthread_mutex_lock(&forks[left_fork]);
        }

        if (!running) {
            pthread_mutex_unlock(&forks[right_fork]);
            pthread_mutex_unlock(&forks[left_fork]);
            break;
        }

        // Makan
        printf("[Filsuf %d] Eating...\n", id);
        eat_counts[id]++;
        int eat_time = rand_r(&seed) % 2 + 1;
        for (int i = 0; i < eat_time && running; i++) {
            sleep(1);
        }

        // Melepaskan garpu
        pthread_mutex_unlock(&forks[right_fork]);
        pthread_mutex_unlock(&forks[left_fork]);
    }
    return NULL;
}

int main() {
    printf("Masukkan jumlah filsuf (min 2): ");
    if (scanf("%d", &num_philosophers) != 1 || num_philosophers < 2) {
        printf("Jumlah minimal 2.\n");
        return 1;
    }

    pthread_t *threads = malloc(num_philosophers * sizeof(pthread_t));
    int *ids = malloc(num_philosophers * sizeof(int));
    forks = malloc(num_philosophers * sizeof(pthread_mutex_t));
    eat_counts = calloc(num_philosophers, sizeof(int));

    for (int i = 0; i < num_philosophers; i++) {
        pthread_mutex_init(&forks[i], NULL);
    }

    for (int i = 0; i < num_philosophers; i++) {
        ids[i] = i;
        pthread_create(&threads[i], NULL, philosopher, &ids[i]);
    }

    // Simulasi berjalan selama 30 detik
    sleep(30);
    running = false;

    for (int i = 0; i < num_philosophers; i++) {
        pthread_join(threads[i], NULL);
    }

    printf("\n===== Laporan Akhir =====\n");
    int max_eats = -1;
    int max_id = -1;
    for (int i = 0; i < num_philosophers; i++) {
        printf("Filsuf %d makan sebanyak %d kali\n", i, eat_counts[i]);
        if (eat_counts[i] > max_eats) {
            max_eats = eat_counts[i];
            max_id = i;
        }
    }
    printf("Filsuf yang paling banyak makan: Filsuf %d (%d kali)\n", max_id, max_eats);

    for (int i = 0; i < num_philosophers; i++) {
        pthread_mutex_destroy(&forks[i]);
    }
    free(threads);
    free(ids);
    free(forks);
    free(eat_counts);

    return 0;
}
