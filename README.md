# MiniLS

Explorador de archivos de consola para Linux, escrito en C.

## Compilación

```sh
gcc -std=c11 -D_POSIX_C_SOURCE=200809L minils.c -o minils
```

## Uso

```sh
./minils --ayuda
./minils ./datos
./minils --recursivo ./datos
./minils --recursivo --tipo f --min-tamano 1024 ./datos
./minils --orden tamano ./datos
./minils --tipo l ./datos
```

El programa lista entradas inmediatas o, con `--recursivo`, sus descendientes. Los enlaces simbólicos se identifican con `lstat` y no se siguen. Los filtros afectan a lo mostrado, no al recorrido. Si un directorio no se puede leer, se informa el error y se continúa con los demás; el código de salida es distinto de cero.

Para preparar el escenario proporcionado, ejecutar `sh preparar_pruebas.sh` desde la carpeta donde se desea crear. El script indica la ruta creada y cómo restaurar el acceso al directorio restringido.
