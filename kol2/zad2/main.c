#include <sys/mman.h>
#include <unistd.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <errno.h>

#define MAX 20

int main(void)
{
	// Korzystając z funkcji POSIX:
	// ____________________________
	// Utwórz segment pamięci współdzielonej o prawach dostępu 600, rozmiarze MAX
	// Jeśli segment już istnieje, to zwróć błąd i zakończ program z wartością 1
	// Jeśli utworzenie segmentu pamięci się nie powiedzie, to też zwróć błąd i zakończ program z wartością 1

	// Przyłącz segment pamięci współdzielonej do procesu, obsłuż błędy i zwróć 1 (w przypadku błędu)
	// Podłączając pamięć ustaw prawa dostępu do mapowanej pamięci: odczyt, zapis
	// Specyfikacja użycia segmentu -  współdzielony przez procesy

    const char *shm_name = "/my_shm";
    int shm_fd;
    int *buf;
    int i;

    shm_fd = shm_open(shm_name, O_CREAT | O_EXCL | O_RDWR, 0600);
    if (shm_fd == -1) {
        perror("shm_open");
        exit(1);
    }

    if (ftruncate(shm_fd, MAX * sizeof(int)) == -1) {
        perror("ftruncate");
        shm_unlink(shm_name);
        exit(1);
    }

    buf = mmap(NULL, MAX * sizeof(int), PROT_READ | PROT_WRITE, MAP_SHARED, shm_fd, 0);
    if (buf == MAP_FAILED) {
        perror("mmap");
        shm_unlink(shm_name);
        exit(1);
    }

    for (i = 0; i < MAX; i++)
    {
        buf[i] = i * i;
        printf("Wartość: %d \n", buf[i]);
    }
    printf("Memory written\n");

	// Odłącz i  usuń segment pamięci współdzielonej
    munmap(buf, MAX * sizeof(int));
    close(shm_fd);
    shm_unlink(shm_name);

    return 0;
}