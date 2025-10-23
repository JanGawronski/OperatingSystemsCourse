#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include <unistd.h>
#include <sys/time.h>

#define MAX_DRUGS      6
#define DRUGS_PER_TEAM 3
#define PATIENT_BATCH  3

int waiting_patients    = 0;
int patient_queue[PATIENT_BATCH];
int drugs_count         = MAX_DRUGS;
int patients_treated    = 0;
int total_patients;
int pharmacists_waiting = 0;

pthread_mutex_t mutex          = PTHREAD_MUTEX_INITIALIZER;
pthread_cond_t  cond_doctor    = PTHREAD_COND_INITIALIZER;
pthread_cond_t  cond_patients  = PTHREAD_COND_INITIALIZER;
pthread_cond_t  cond_pharmacist= PTHREAD_COND_INITIALIZER;
pthread_cond_t  cond_refilled  = PTHREAD_COND_INITIALIZER;

static void print_time() {
    struct timeval tv;
    gettimeofday(&tv, NULL);
    time_t t = tv.tv_sec;
    struct tm *lt = localtime(&t);
    printf("%02d:%02d:%02d", lt->tm_hour, lt->tm_min, lt->tm_sec);
}

static int rnd(int a, int b) {
    return a + rand() % (b - a + 1);
}

void* patient_thread(void* arg) {
    int id = (int)(long)arg;
    while (1) {
        int travel = rnd(2,5);
        print_time(); printf(" - Pacjent(%d): Idę do szpitala, będę za %d s.\n", id, travel);
        sleep(travel);

        pthread_mutex_lock(&mutex);
        while (waiting_patients >= PATIENT_BATCH) {
            int stroll = rnd(1,3);
            print_time(); printf(" - Pacjent(%d): za dużo pacjentów, wracam później za %d s.\n", id, stroll);
            pthread_mutex_unlock(&mutex);
            sleep(stroll);
            pthread_mutex_lock(&mutex);
        }
        patient_queue[waiting_patients] = id;
        waiting_patients++;
        print_time(); printf(" - Pacjent(%d): czeka %d pacjentów na lekarza.\n",
                             id, waiting_patients);
        if (waiting_patients == PATIENT_BATCH && drugs_count >= DRUGS_PER_TEAM) {
            print_time(); printf(" - Pacjent(%d): budzę lekarza.\n", id);
            pthread_cond_signal(&cond_doctor);
        }
        pthread_cond_wait(&cond_patients, &mutex);
        pthread_mutex_unlock(&mutex);

        print_time(); printf(" - Pacjent(%d): kończę wizytę.\n", id);
        return NULL;
    }
}

void* pharmacist_thread(void* arg) {
    int id = (int)(long)arg;
    int travel = rnd(5,15);
    print_time(); printf(" - Farmaceuta(%d): Idę do szpitala, będę za %d s.\n", id, travel);
    sleep(travel);

    pthread_mutex_lock(&mutex);
    while (drugs_count == MAX_DRUGS) {
        print_time(); printf(" - Farmaceuta(%d): czekam na opróżnienie apteczki.\n", id);
        pthread_cond_wait(&cond_pharmacist, &mutex);
    }
    pharmacists_waiting++;
    print_time(); printf(" - Farmaceuta(%d): budzę lekarza.\n", id);
    pthread_cond_signal(&cond_doctor);

    pthread_cond_wait(&cond_refilled, &mutex);
    print_time(); printf(" - Farmaceuta(%d): zakończyłem dostawę.\n", id);
    pthread_mutex_unlock(&mutex);
    return NULL;
}

void* doctor_thread(void* arg) {
    (void)arg;
    pthread_mutex_lock(&mutex);
    while (patients_treated < total_patients) {
        while (!((waiting_patients >= PATIENT_BATCH && drugs_count >= DRUGS_PER_TEAM)
              || (pharmacists_waiting > 0 && drugs_count < DRUGS_PER_TEAM))) {
            pthread_cond_wait(&cond_doctor, &mutex);
        }

        if (pharmacists_waiting > 0 && drugs_count < DRUGS_PER_TEAM) {
            print_time(); printf(" - Lekarz: przyjmuję dostawę leków.\n");
            sleep(rnd(1,3));
            drugs_count = MAX_DRUGS;
            pharmacists_waiting = 0;
            pthread_cond_broadcast(&cond_refilled);
            pthread_cond_broadcast(&cond_pharmacist);
            print_time(); printf(" - Lekarz: zasypiam.\n");
            continue;
        }

        int ids[PATIENT_BATCH];
        for (int i = 0; i < PATIENT_BATCH; ++i) {
            ids[i] = patient_queue[i];
        }
        for (int i = PATIENT_BATCH; i < waiting_patients; ++i)
            patient_queue[i - PATIENT_BATCH] = patient_queue[i];
        waiting_patients -= PATIENT_BATCH;

        print_time(); printf(" - Lekarz: konsultuję pacjentów %d, %d, %d.\n",
                             ids[0], ids[1], ids[2]);
        drugs_count -= DRUGS_PER_TEAM;
        if (drugs_count < DRUGS_PER_TEAM)
            pthread_cond_signal(&cond_pharmacist);

        pthread_mutex_unlock(&mutex);
        sleep(rnd(2,4));
        pthread_mutex_lock(&mutex);

        pthread_cond_broadcast(&cond_patients);
        patients_treated += PATIENT_BATCH;

        print_time(); printf(" - Lekarz: zasypiam.\n");
    }
    pthread_mutex_unlock(&mutex);
    return NULL;
}

int main(int argc, char *argv[]) {
    if (argc != 3) {
        fprintf(stderr, "Usage: %s <n_patients> <n_pharmaceuts>\n", argv[0]);
        return EXIT_FAILURE;
    }
    total_patients = atoi(argv[1]);
    int n_pharm    = atoi(argv[2]);
    if (total_patients <= 0 || n_pharm <= 0) {
        fprintf(stderr, "Both parameters should be > 0\n");
        return EXIT_FAILURE;
    }

    srand(time(NULL));
    pthread_t doc;
    pthread_create(&doc, NULL, doctor_thread, NULL);

    pthread_t *patients   = malloc(sizeof(pthread_t) * total_patients);
    pthread_t *pharmacists= malloc(sizeof(pthread_t) * n_pharm);

    for (int i = 0; i < total_patients; ++i)
        pthread_create(&patients[i],    NULL, patient_thread,    (void*)(long)(i+1));
    for (int i = 0; i < n_pharm;    ++i)
        pthread_create(&pharmacists[i], NULL, pharmacist_thread, (void*)(long)(i+1));

    for (int i = 0; i < total_patients; ++i)
        pthread_join(patients[i], NULL);
    for (int i = 0; i < n_pharm;    ++i)
        pthread_join(pharmacists[i], NULL);
    pthread_join(doc, NULL);

    free(patients);
    free(pharmacists);
    return 0;
}
