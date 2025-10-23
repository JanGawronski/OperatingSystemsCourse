# Biblioteki

Co to są biblioteki?

Biblioteka jest zbiorem implementacji zachowań, opisanych w języku programowania, która ma dobrze zdefiniowany interfejs, przez który zachowania są wywoływane [Wikipedia] "program library" jest plikiem zawierającym skompilowany kod i dane, które będą włączone potem do programu/programów, umożliwiają modularne programowanie, szybszą rekompilację i łatwiejsze uaktualnienia [The Linux Documentation Project]

- Biblioteki można podzielić na trzy rodzaje: : statyczne, współdzielone i dynamicznie łądowane
- Statyczne biblioteki są dołączane do programu wykonywalnego przed jego uruchomieniem
- Współdzielone biblioteki są ładowane w momencie uruchomienia programu i mogą być współdzielone z innymi programami
- Dynamicznie ładowane biblioteki są ładowane, gdy program wykonywalny się wykonuje.

## Biblioteki statyczne (Static Libraries)

- Biblioteki statyczne są zbiorami plików obiektowych. Zazwyczaj mają rozszerzenie ".a" .
- Biblioteki statyczne pozwalają użytkownikom linkować się do plików obiektowych bez rekomplilacji kodu. Pozwalają także dystrybuować biblioteki bez rozpowszechniania kodu źródłowego.

•Przykłady:

```c
my_library.h
#pragma once
namespace my_library {
    extern "C" void my_library_function();
}
```

```c
my_library.c
...
#include "my_library.h"
void my_library_function() {
...
}
```

```c
main.c
#include "my_library.h"
int main() {
    my_library_function();
}
```

Przykład – kompilacja z plikami obiektowymi

```
$ gcc -c my_library.c
$ gcc -c main.c
$ gcc main.o my_library.o –o main
$ ./main
```

Przykłady – kompilacja jako biblioteka statyczna

```
$ gcc -c my_library.c
$ ar rcs libmy_library.a my_library.o
$ gcc -c main.c
$ gcc main.o libmy_library.a –o main
$ ./main
...
$ gcc main.o –l my_library –L ./ -o main
$ ./main
```

## Biblioteki współdzielone (Shared Libraries)

- Biblioteki współdzielone są ładowane gdy program jest ładowany. Wszystkie programy mogą współdzielić dostęp do współdzielonych bibliotek i będzie uaktualniona (upgraded) jeśli nowa wersja bliblioteki zostanie zainstalowana
- Może być zainstalowanych wiele wersji bibliotek, by pozwolić progamom ze specyficznymi potrzebami na używanie konkretnej wersji biblioteki
- Biblioteki te mają zazwyczaj rozszerzenie .so
- Biblioteki współdzielone używają specyficznej reguły nazewnictwa
- Każda biblioteka ma "soname" zaczynające się do prefiksu "lib" , po których następuje nazwa (name) biblioteki, po czym rozszerzenie ".so" ta następnie kropkę i wersję biblioteki (version numer).
- Każda biblioteka ma także nazwę rzeczywistą "real name" – nazwę pliku z kodem biblioteki. Rzeczywista nazwa "real name" obejmuje "soname", kropkę, version number i opcjonalnie kropkę i release number.
- Oba numery (version i release) umożliwiają wybór dokładnej wersji biblioteki.
- Dla jednej biblioteki współdzielonej system często ma wiele linków wskazujących na tę samą nazwę

Przykład:

soname  
/usr/lib/libreadline.so.3

Linkowanie do realname:  
/usr/lib/libreadline.so.3.0

Lub:  
/usr/lib/libreadline.so

Linkowanie do:  
/usr/lib/libreadline.so.3

Przykłady –Kompilowanie biblioteki współdzielonej

```
$ gcc -fPIC –c my_library.c
(-fPIC position independent code, potrzebny do kodu biblioteki współdzielonej)

$ gcc -shared –Wl,-soname,libmy_library.so.1 \
-o libmy_library.so.1.0.1 my_library.o –lc

$ ln –s libmy_library.so.1.0.1 libmy_library.so.1
$ ln –s libmy_library.so.1 libmy_library.so
```

Przykład – użycie biblioteki współdzielonej

```
$ gcc main.c –lmy_library –L ./  -Wl,-rpath,. -o main
$ ./main
```

- Problemem jest, że mamy stałą ścieżkę do biblioteki
- Biblioteka musi być w tym samym katalogu
- Położenie bibliotek współdzielonych może się różnić w zależności do systemu.
- $LD_LIBRARY_PATH służy do ustawienia ścieżki poszukiwań bibliotek współdzielonych
- Kiedy program wymagający bibliotek współdzielonych jest uruchomiony, system poszukuje ich w katalogach podanych w $LD_LIBRARY_PATH .
- Jeśli chcesz zainstalować swoją bibliotekę w systemie, możesz skopiować pliki .so do jednej ze standardowych katalogów - /usr/lib i wywołać ldconfig
- Każdy program używający biblioteki może teraz odwołać się do niej poprzez –lmy_library i system znajdzie ją w /usr/lib
- Aby system podczas uruchamiania naszego programu zawsze (niezależnie od zmiennej LD_LIBRARY_PATH) szukał bibliotek w dodatkowym folderze, np. w bieżącym, należy podczas kompilacji dodać tę ścieżkę przy pomocy argumentu: -Wl,-rpath.

## Biblioteki ładowane dynamicznie (Dynamically Loaded Libraries)

- Dynamicznie ładowane biblioteki są ładowane przez sam program z poziomu kodu źródłowego.
- Biblioteki są zbudowane jako standardowe obiekty lub biblioteki współdzielone, jedyną różnicą jest to, że biblioteki nie są ładowane podczas fazy linkowania przy kompilacji lub uruchomienia, ale w punkcie ustalonym przez programistę.
- Funkcje odpowiedzialne za operacje na bibliotekach ładowanych dynamicznie:

```
void* dlopen(const char *filename, int flag); - Otwiera bibliotekę, przygotowuje ją do użycia i zwraca wskaźnik/uchwyt na bibliotekę.
void* dlsym(void *handle, char *symbol); - Przegląda bibliotekę szukając specyficznego symbolu.
void dlclose(); - Zamyka bibliotekę .
```

```c
#include <dlfcn.h>
int main() {
    void *handle = dlopen("libmy_library.so", RTLD_LAZY);
    if(!handle){/*error*/}

    void (*lib_fun)();
    lib_fun = (void (*)())dlsym(handle,"my_library_function");

    if(dlerror() != NULL){/*error*/}

    (*lib_fun)();

    dlclose(handle);
}
```