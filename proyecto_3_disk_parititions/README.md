# Visualizador de particiones de discos MBR/GPT

## Integrantes

- Juan Sebastian Muñoz Ruiz: <juanmunozr@unicauca.edu.co>
- Juan Felipe Gallardo Orozco: <juangallardo@unicauca.edu.co>

## Planteamiento del problema

Un disco se inicializa con uno de dos esquemas de particionado. En MBR, la tabla
de particiones está en el primer sector (LBA 0), a un desplazamiento de 446
bytes, con cuatro entradas de 16 bytes; una de ellas puede ser una partición
extendida que encadena particiones lógicas mediante EBR. En GPT, el LBA 0 es un
MBR de protección con una sola partición de tipo `0xEE`, el LBA 1 es el
encabezado de la tabla (firma `EFI PART`) y a continuación está el arreglo de
descriptores de 128 bytes.

`listpart` recibe la ruta de un disco, detecta el esquema e imprime cada
partición con su tipo, sector inicial, sector final y tamaño en bytes; en GPT
también el nombre. El dispositivo se abre con `O_RDONLY`, de modo que el
programa no puede escribir en él.

## Compilar y ejecutar

```bash
make
lsblk                       # identificar el disco
sudo ./listpart /dev/sda
sudo ./listpart /dev/nvme0n1
```

## Pruebas

```bash
make test
```

No requieren root: crean disk images (archivos) con `sfdisk` y comparan la
salida con lo que reporta `sfdisk -d`. Cubren MBR con particiones lógicas, GPT
con tipos conocidos y desconocidos, un disco de 3 TiB (LBA de 64 bits), una
cadena de EBR en ciclo, errores de lectura y que las imágenes no se modifiquen.

## Organización del código

| Archivo | Contenido |
| --- | --- |
| `mbr.h`, `mbr.c` | Estructuras del MBR y tipos de partición MBR |
| `gpt.h`, `gpt.c` | Encabezado y descriptores GPT, tipos por GUID |
| `main.c` | Lectura de sectores, detección del esquema e impresión |
| `test/run_tests.sh` | Pruebas sobre disk images |

## Documentación

```bash
make doc                    # genera docs/html con Doxygen
xdg-open docs/html/index.html
```

## Limpieza

`make clean` borra todo lo que `make`, `make doc` y `make test` generan: los
objetos (`*.o`), el ejecutable `listpart` y la carpeta `docs`. Las disk images
de las pruebas se crean en un directorio temporal que se borra al terminar.
