# MiniLS

Explorador de archivos de consola para Linux, escrito en C.

## Compilación

Desde la carpeta del proyecto, ejecutar:

```sh
gcc -std=c11 -D_POSIX_C_SOURCE=200809L -Wall -Wextra -Wpedantic minils.c -o minils
```

## Preparar las pruebas

Para crear los archivos y directorios de prueba:

```sh
D=$(sh preparar_pruebas.sh)
```

La variable $D guarda la ruta de la carpeta generada.
Se recomienda realizar las pruebas sin sudo.

## Uso

```sh
./minils --ayuda
./minils "$D"
./minils --recursivo "$D"
./minils --tipo f "$D"
./minils --recursivo --tipo f --min-tamano 1024 "$D"
./minils --orden tamano "$D"
./minils --tipo l "$D"
```

El programa lista los archivos y directorios de una ruta.
Con --recursivo también recorre los subdirectorios, sin seguir
los enlaces simbólicos.

Los filtros afectan a lo que se muestra, no al recorrido.
Si un directorio no se puede leer, se informa el error y
se continúa con los demás.

Para consultar el código de salida después de una ejecución:

```sh
echo $?
```

Al terminar las pruebas, se pueden recuperar los permisos
del directorio restringido con:

```sh
chmod 700 "$D/sin_acceso"
```
