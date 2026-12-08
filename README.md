# MiniLS — INF-325 Sistemas Operativos

Implementación en C de `minils`, herramienta de consola para inspeccionar directorios, permisos, i-nodos, enlaces y metadatos en Linux mediante llamadas POSIX.

## Compilación

```bash
gcc -std=c11 -D_POSIX_C_SOURCE=200809L -Wall -Wextra minils.c -o minils
```

## Uso

```bash
./minils [--recursivo] [--tipo f|d|l] [--min-tamano N] [--orden nombre|tamano] RUTA
./minils --ayuda
```

## Escenario de pruebas

```bash
sh preparar_pruebas.sh
```
