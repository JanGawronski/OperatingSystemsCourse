## Optymalizacja

(https://gcc.gnu.org/onlinedocs/gcc/Optimize-Options.html)

**-O**  
Kompilator próbuje optymalizować kod i czas wykonania, bez wykonywania operacji znacząco zwiększających czas kompilacji.

**-O1**  
Możliwy dłuższy czas kompilacji, zużywa dużo pamięci dla dużych funkcji.

**-O2**  
Używa jeszcze więcej opcji optymalizacji, które nie powodują znaczącego zwiększenia rozmiaru programu w porównaniu do `-O`. Zwiększa czas kompilacji i wydajność kodu; zawiera wszystkie flagi z `-O` oraz dodatkowe.

**-O3**  
Zawiera wszystkie flagi z `-O2` oraz dodatkowe, agresywniejsze optymalizacje.

**-O0**  
Ogranicza czas kompilacji, wartość domyślna (brak optymalizacji).

**-Os**  
Optymalizacja rozmiaru: używa wszystkich flag `-O2`, które nie zwiększają rozmiaru kodu, oraz dodatkowych flag zmniejszających rozmiar.


## Pomiar czasu

### Funkcje czekania

```c
#include <unistd.h>

unsigned int sleep(unsigned int seconds);
```

```c
#include <time.h>

int nanosleep(const struct timespec *req, struct timespec *rem);

struct timespec {
    time_t tv_sec;  /* seconds */
    long tv_nsec;   /* nanoseconds */
};
```

### Zegary POSIX

- Typ danych `clock_t` – reprezentuje takty zegara.  
- Typ danych `clockid_t` – reprezentuje określony zegar POSIX.  
- Zalecany zegar: `CLOCK_REALTIME` — ogólnosystemowy zegar czasu rzeczywistego.

```c
#include <time.h>

/* odczytuje rozdzielczość zegara określonego w clk_id */
int clock_getres(clockid_t clk_id, struct timespec *res);

/* pobranie wartości zegara */
int clock_gettime(clockid_t clk_id, struct timespec *tp);

/* ustawienie wartości zegara */
int clock_settime(clockid_t clk_id, const struct timespec *tp);
```

```c
#include <sys/times.h>

/* pobiera czasy CPU procesu i wypełnia strukturę tms */
clock_t times(struct tms *buffer);
```

Pola struktury `tms`:
- `tms_utime` – czas CPU wykonywania procesu w trybie użytkownika  
- `tms_stime` – czas CPU wykonywania procesu w trybie jądra  
- `tms_cutime` – suma czasów CPU wykonywania procesu i wszystkich jego potomków w trybie użytkownika  
- `tms_cstime` – suma czasów CPU wykonywania procesu i wszystkich jego potomków w trybie jądra

**Bibliografia**  
Robert Love, "Linux Kernel Development. A thorough guide to the design and implementation of the Linux kernel", Novell Press, Third edition, 2010.


## Zarządzanie pamięcią

Typowa organizacja pamięci w procesie:

![organizacja_pamieci](images/memory_organization.png)

#### Unix. Funkcje do alokacji pamięci dynamicznej w programach
Alokacja pamięci: (standard ANSI C)

- `malloc` – alokuje wskazaną liczbę bajtów; zawartość pamięci nieokreślona.  
- `calloc` – alokuje przestrzeń dla n obiektów o danym rozmiarze; wypełnia pamięć zerami.  
- `realloc` – zmienia rozmiar wcześniej zaalokowanego obszaru (może przesunąć blok).  
- `free` – zwalnia pamięć wskazaną przez `ptr`.

```c
#include <stdlib.h>

void *malloc(size_t size);
void *calloc(size_t nobj, size_t size);
void *realloc(void *ptr, size_t newsize);
void free(void *ptr);
```

### Unix. Funkcje do zarządzania pamięcią.
- Funkcje alokujące są na ogół implementowane za pomocą funkcji systemowej sbrk(2), które rozszerza lub zawęża stertę procesu 
- Choć wywołanie funkcji sbrk może rozszerzyć lub zawęzić pamięć procesu, to jednak większość wersji funkcji malloc i free nigdy nie zmniejsza rozmiaru pamięci procesu – zwalniana pamięć staje się dostepna dla kolejnych alokacji, ale nie powraca do jądra systemu – jest utrzymywana w puli, którą dysponuje funkcja malloc.
- Uwaga: większość implementacji alokuje nieco więcej pamięci, niż jest to wymagane, dodatkowy obszar jest używany do przechowywania specjalnych danych jak: rozmiar alokowanego bloku, wskaźnika do kolejnego bloku do alokacji.


### Inne funkcje mechanizmu alokacji: `mallinfo`

`mallinfo` (jeśli dostępne) dostarcza charakterystyki mechanizmu alokacji:

```c
struct mallinfo mallinfo(void);

/* przykładowe pola (implementacja może się różnić) */
unsigned long arena;    /* total space */
unsigned long ordblks;  /* number of ordinary blocks */
unsigned long smblks;   /* number of small blocks */
unsigned long hblkhd;   /* space in holding block headers */
unsigned long hblks;    /* number of holding blocks */
unsigned long usmblks;  /* space in small blocks in use */
unsigned long fsmblks;  /* space in free small blocks */
unsigned long uordblks; /* space in ordinary blocks in use */
unsigned long fordblks; /* space in free ordinary blocks */
unsigned long keepcost; /* space penalty if keep option is used */
```

### Użycie obszarów pamięci
Przykładowy program:
```c
int main(int argc, char *argv[])
{
    return 0;
}
```

Proces zawiera obszary odpowiadające sekcjom tektu, danych i bss \
Zakładając, że proces jest dynamicznie zlinkowany z biblioteką C, analogiczne trzy obszary pamięci istnieją także dla libc.so (biblioteka c) oraz dla ld.so (linkera dynamicznego) \
Proces posiada także obszar pamięci odpowiadający za stos
Poniższe dane w pliku `/proc/<pid>/maps` przedstawiają obszary pamięci, mają postać:
początek obszaru-koniec obszaru prawa dpstępu duży:mały iwęzeł plik
![uzycie_obszarow_pamieci](images/memory_usage.png)

Pierwsze trzy wiersza, to sekcja tekstu, danych i bss biblioteki C (libc.so) \
Następne dwa wiersze to sekcje kodu i danych programu wykonywalnego \
Następne trzy wiersze to sekcja tekstu, danych i bss linkera dynamicznego (ld.so) \
Ostatni wiersz to obszar stosu \
Cała przestrzeń adresowa zajmuje około 1340KB, ale tylko 40KB są zapisywalne i prywatne \
Jeśli obszar pamięci jest współdzielony lub niemodyfikowalny, jądro przechowuje  tylko jedną jego kopię w pamięci \
Dlatego biblioteka C potrzebuje tylko 1212KB pamięci fizycznej dla wszystkich procesów \
Obszary pamięci bez zmapowanego pliku i o i-węźle 0 – są to strony zerowe (zero page): mapowania zawierające tylko zera
Przez zmapowanie strony zerowej na zapisywalne obszary pamięci, obszar jest ”inicjalizowany” zerami, co jest oczekiwane dla bss

**Bibliografia**  
Robert Love, "Linux Kernel Development", Novell Press, Third edition, 2010.


## GNU Make

### Co to jest Make?
- Narzędzie generacji kodu wykonywalnego
- Uwzględnia modyfikacje plików źródłowych

### Możliwości
- Automatycznie określa, które pliki potrzebują uaktualnienia
- Nie ograniczony do szczególnego języka
- Użytkownik końcowy może zbudować i zainstalować pakiet bez znajomości szczegółów, jak to przeprowadzić

### Reguły (rules) i cele (targets)
- Reguła (rule) w pliku makefile mówi użytkownikowi jak wykonywać serie poleceń by zbudować plik docelowy z plików źródłowych
- Określa listę zależności dla pliku docelowego


```
target: dependencies ...
    commands
```

### Budowa procesu
- Kompilator pobiera pliki źródłowe i wyjściowe pliki obiektowe (object files). 
- Linker pobiera pliki obiektowe i tworzy plik wykonywalny

Przykładowy prosty Makefile:

```make
all: hello

hello: main.o factorial.o hello.o
    gcc main.o factorial.o hello.o -o hello

main.o: main.c
    gcc -c main.c

factorial.o: factorial.c
    gcc -c factorial.c

hello.o: hello.c
    gcc -c hello.c

clean:
    rm -f *.o hello
```

Przykład z użyciem zmiennych:

```make
CC = gcc
CFLAGS = -c -Wall

all: hello

hello: main.o factorial.o hello.o
    $(CC) main.o factorial.o hello.o -o hello

main.o: main.c
    $(CC) $(CFLAGS) main.c

factorial.o: factorial.c
    $(CC) $(CFLAGS) factorial.c

hello.o: hello.c
    $(CC) $(CFLAGS) hello.c

clean:
    rm -f *.o hello
```

Użycie:
- `make` — wykonuje domyślny target (pierwszy).  
- `make <target>` — wykonuje konkretny cel, np. `make clean`.

---

### GDB: GNU Debugger

### Co to jest GDB?
Debugger pozwalający obserwować wykonanie programu, zatrzymywać je w punktach kontrolnych, badać zmienne, stos wywołań i przyczyny awarii.

### Zastosowania GDB
- Uruchamianie programu pod kontrolą i wpływanie na jego wykonanie.  
- Zatrzymywanie programu przy spełnionym warunku.  
- Analiza stanu programu po zatrzymaniu.  
- Modyfikacja programu / testowanie poprawek.

### Kompilacja z debugowaniem
Dodaj flagę `-g` do kompilacji:

```sh
gcc [other flags] -g <source files> -o <output file>
```

### Uruchamianie GDB
- `gdb` lub `gdb my_prog.x` — wchodzi w tryb GDB (`(gdb)`).  
- Jeśli nie podano pliku podczas uruchamiania: `(gdb) file my_prog.x`.

### Uruchomienie programu w GDB
- `(gdb) run`

### Breakpoints
- Ustawienie breakpointu w pliku: `(gdb) break my_file.c:7`  
- Ustawienie w funkcji: `(gdb) break myfunc`  
- Breakpoint warunkowy: `(gdb) break file1.c:6 if i >= ARRAYSIZE`

### Kontynuacja po breakpoint
- `(gdb) continue` — kontynuuje do następnego breakpointu.  
- `(gdb) step` — wykonuje pojedynczy krok (wchodzi w funkcje).  
- `(gdb) next` — wykonuje pojedynczy krok, ale nie wchodzi do funkcji.

Różnica `next` vs `step`: `next` przejdzie do następnej linii w bieżącej funkcji; `step` wejdzie do wywołanych funkcji.

Mamy część kodu i przyjmujemy, że znajdujemy się w linii foo() znajdującej się w funkcji int main.

![Diagram pokazujący różnicę między next a step](images/next_step.png)

Jeżeli napiszemy next, przemieścimy się do następnej linii, którą jest „}” w funkcji int main(). \
Jeżeli napiszemy step; przemieścimy się do pętli for wewnątrz funkcji foo().

### Zmienne
- Wyświetlenie wartości: `(gdb) print my_var`  
- Wyświetlenie w formacie hex: `(gdb) print/x my_var`

### Inne użyteczne polecenia
- `backtrace` — wyświetla stos wywołań.  
- `finish` — wykonaj do końca bieżącej funkcji.  
- `delete` — usuń wskazany breakpoint.  
- `info breakpoints` — pokaż informacje o breakpointach.  
- `help` — pomoc dla poleceń.

**Bibliografia**  
- University of Maryland Computer Science Department Tutorials  
- Tutorialspoint  
- Official website of GNU Operating System