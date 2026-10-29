# IFJ-IAL

# Potřebné nástroje
## clang-tidy
- linter, který je součástí clang
- nastavení je v souborech .clang-tidy

### Testované soubory
- soubory *c a *.h ve složkách src/ a include/

### Instalace
#### Ubuntu (WSL)
- sudo apt install clang-tidy

### Spuštění
- cmake -B build -t linter
- před commitem (při neúspěchu nebude commit proveden)
- GitHub actions

### Doporučení
Před každým commitem přeložte projekt, popř. aspoň spusťte manuálně

## clang-format
- formater, který je součástí clang
- nastavení je v .clang-format

### Formátované soubory
- soubory *c a *.h ve složkách src/ a include/ a tests/

### Instalace
#### Ubuntu (WSL)
sudo apt install clang-format

### Spuštění
- cmake -B build -t format
- před commitem (při neúspěchu nebude commit proveden)
- GitHub actions

### Zákl. nastavení
- šířka sloupce: 120 znaků
- zarovnání:
    - komentářů až po 5 po sobě jdoucích řádků
    - operátorů přířazení "="
    - typů deklarací
- odsazení: 4 mezery
- znak '{' vždy na řádku funkce, for atd.
- ptr vždy nalevo
- line ending: LF

### Doporučení
Před každým commitem přeložte projekt, popř. aspoň spusťte manuálně

## pre-commit
- nástroj na automatické spouštění hooků, před commity

### Instalace a registrace
1. sudo apt install pre-commit
2. pre-commit install (uvnitř projektu)

## Criterion
- knihovna pro unit testy v jazyce C

### Instalace
#### Ubuntu (WSL)
- sudo apt-get install libcriterion-dev
