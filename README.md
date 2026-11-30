# Main con readings.txt:

gcc -Wall -Wextra -g main.c estructuras.c -o main.exe

.\main.exe readings.txt

# Benchmarks punto 4:

gcc -o2 -std=c11 bench_busqueda.c busqueda.c estructuras.c -o bench.exe

\.\bench.exe

U otra version:

\.\bench.exe rapido

# Generar otros archivos de prueba

gcc generador.c -o generador.exe

.\generador.exe

# Main con cualquier archivo

.\main.exe NOMBRE.txt

-----------EJEMPLO--------------------------

.\main.exe dataset_medium_sorted.txt
