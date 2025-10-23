# Środowisko pracy

W tym ćwiczeniu zgłębimy kluczowe narzędzia i praktyki niezbędne do efektywnego tworzenia, budowania i debugowania aplikacji w języku C.

Pliki Makefile są nieodłącznym elementem procesu kompilacji w środowiskach Unix-like. Pozwalają one na zdefiniowanie zestawu instrukcji potrzebnych do budowania aplikacji: kompilację źródeł, linkowanie bibliotek oraz zarządzanie zależnościami między plikami. Podczas tego ćwiczenia nauczymy się tworzyć i zarządzać plikami Makefile, co pozwoli na zautomatyzowanie procesu kompilacji i ułatwi pracę nad projektami programistycznymi.

Środowiska programistyczne (IDE) są niezastąpione dla każdego programisty. W ćwiczeniu przyjrzymy się popularnym IDE dla języka C i ich funkcjom, które pomagają w tworzeniu, debugowaniu i testowaniu aplikacji.

Techniki debugowania są nieodzowne w procesie rozwoju oprogramowania. W trakcie ćwiczenia poznamy metody debugowania w języku C: korzystanie z debuggera, wstawianie punktów kontrolnych oraz analizowanie zmiennych działającego programu.

## Zadanie

1. Zapoznaj się z koncepcją plików Makefile: https://www.gnu.org/software/make/manual/html_node/Introduction.html

1. Zainstaluj/skonfiguruj IDE, w którym będziesz pracować przez resztę laboratoriów (np. VS Code, Vim itp.).

2. Stwórz nowy projekt w wybranym IDE.

3. Napisz prosty program `countdown.c`, który w pętli odlicza od 10 do 0 i wypisuje aktualną liczbę na konsolę (każda liczba w nowej linii).

4. Stwórz plik `Makefile`, za pomocą którego skompilujesz program.
   - Makefile powinien zawierać co najmniej trzy targety: `all`, `countdown`, `clean`.
     - `all` — buduje wszystkie targety (na razie tylko `countdown`).
     - `countdown` — buduje program `countdown.c`.
     - `clean` — usuwa pliki binarne, czyści stan projektu.
   - Użyj zmiennych `CC` oraz `CFLAGS` do zdefiniowania kompilatora (`gcc`) i flag kompilacji (np. `-Wall`, `-std=c17`, ...).
   - W Makefile powinien być też specjalny target `.PHONY`.

5. Skompiluj i uruchom program.

6. Korzystając z `gdb` (lub `lldb`) zademonstruj poniższe:
   1. zatrzymywanie programu (breakpoint) wewnątrz pętli
   2. podejrzenie aktualnego indeksu pętli
   3. kontynuację wykonywania programu
   4. wypisanie kolejnego indeksu
   5. usunięcie breakpoint-a
   6. kontynuowanie działania programu do końca

   - Dokumentacja gdb: https://sourceware.org/gdb/current/onlinedocs/gdb.html/
   - Przykładowa sesja: https://sourceware.org/gdb/current/onlinedocs/gdb.html/Sample-Session.html#Sample-Session
   - Dokumentacja lldb: https://lldb.llvm.org/use/tutorial.html

7. Skonfiguruj swoje IDE do współpracy z Makefile. Postaw breakpoint (graficznie, klikając) w środku pętli. Uruchom program w trybie Debug i zademonstruj wszystkie podpunkty z pkt. 7.
