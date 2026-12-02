# Bitacora del laboratorio - Sesion 11 - discos y particiones

Fecha: 2026-11-24

Primera parte: discos virtuales
Disco MBR

2. 

Al ejecutar `sudo fdisk /dev/sdb` en la terminal, se mostro:

Welcome to fdisk (util-linux 2.41.5).
Changes will remain in memory only, until you decide to write them.
Be careful before using the write command.

Command (m for help): q

Posteriormente ejecutamos el comando `sudo fdisk /dev/sdb` y se muestra la siguiente tabla:

NAME    MAJ:MIN     RM      SIZE    RO   TYPE   MOUNPOINTS
sdb       8:16       0        1G     0   disk
-sdb1     8:17       0      300M     0   part       
-sdb2     8:18       0      200M     0   part
-sdb3     8:19       0        1K     0   part
-sdb4     8:21       0      200M     0   part

La partición extendida no se formatea porque actúa únicamente como contenedor de particiones lógicas. No almacena datos directamente: el sistema de archivos se crea dentro de cada partición lógica. Formatearla destruiría la información de las lógicas que contiene.

5.

con `fdisk -l`

NAME    FSTYPE FSVER LABEL UUID                              FSAVAIL FSUSE% MOUNTPOINTS
sdb
-sdb1 vfat  FAT32 FAT   FA84-163B                             299.4M     0% /mnt/sdb1 
-sdb2 vfat  FAT32 FAT   260E-5DFC                             196.9M     0% /mnt/sdb2
-sdb3
sdb5 ext4   1.0 logica d2b900cd-853b-439f-8613-b20ac9f950df   167.9M     0% /mnt/sdb5


con `df -h`

Filesystem      Size  Used Avail Use% Mounted on
udev            1.9G     0  1.9G   0% /dev
tmpfs           383M  1.3M  383G   1% /run
/dev/sda1        38G  5.9G   30G  17% /
tmpfs           1.9G   12k  1.9G   1% /dev/shm
tmpfs           5.0M  8.0k  5.0M   1% /run/lock
tmpfs           1.9G   16k  1.9G   1% /tmp
tmpfs           383M  116k  383M   1% /run/user/1000
tmpfs           1.0M     0  1.0M   1% /run/credentials/systemd-journald.service
/dev/sdb1       300M  4.0k  300M   1% /mnt/sdb1
/dev/sdb5       182M   64k  168M   1% /mnt/sdb5
/dev/sdb2       197M   512  197M   1% /mnt/sdb2

El tamaño que muestra fdisk -l es el de la partición completa, mientras que df -h muestra el espacio útil del sistema de archivos. La diferencia se debe a los metadatos que cada sistema de archivos crea al formatear: en ext4 el journal, las tablas de inodos y el espacio reservado para root; en FAT32 el sector de arranque y las tablas FAT. Por eso df siempre informa de menos espacio, y la diferencia es mayor en ext4 que en FAT32.

Disco GPT

3. 

comando `lsblk -f /dev/sdc`

NAME   FSTYPE FSVER LABEL UUID                                 FSAVAIL FSUSE% MOUNTPOINTS
sdc                                                                           
├─sdc1 vfat   FAT32       DB6D-098F                                           
├─sdc2 ext4   1.0   datos 4b38660e-884d-4f0e-9aac-c8b6ab892bb4                
└─sdc3 swap   1           62e10e7b-a729-4220-ba64-f7a7b47c1175                [SWAP]



comando `sudo sfdisk --dump /dev/sdc`
label: gpt
label-id: 74B284CE-CC13-4901-8318-8374B9F04A92
device: /dev/sdc
unit: sectors
first-lba: 2048
last-lba: 2097118
sector-size: 512

/dev/sdc1 : start=        2048, size=      204800, type=C12A7328-F81F-11D2-BA4B-00A0C93EC93B, uuid=822D2569-BA95-429D-9DB6-D8677C4DD151, name="arranque"
/dev/sdc2 : start=      206848, size=     1228800, type=0FC63DAF-8483-4772-8E79-3D69D8477DE4, uuid=0E2AAFE5-2656-4EE1-B2E4-9590EF9A5EA3, name="datos"
/dev/sdc3 : start=     1435648, size=      659456, type=0657FD6D-A4AB-43C4-84E5-0933C84B4F4F, uuid=7F629DD3-FD04-4FB3-82E6-C6DBB287F065, name="intercambio"

4.

comando `sudo fdisk -l /dev/sdb`
Disk /dev/sdb: 1 GiB, 1073741824 bytes, 2097152 sectors
Disk model: VBOX HARDDISK   
Units: sectors of 1 * 512 = 512 bytes
Sector size (logical/physical): 512 bytes / 512 bytes
I/O size (minimum/optimal): 512 bytes / 512 bytes
Disklabel type: dos
Disk identifier: 0x6bdb97ff

Device     Boot   Start     End Sectors  Size Id Type
/dev/sdb1          2048  616447  614400  300M 83 Linux
/dev/sdb2        616448 1026047  409600  200M  b W95 FAT32
/dev/sdb3       1026048 2097151 1071104  523M  5 Extended
/dev/sdb5       1028096 1437695  409600  200M 83 Linux


comando `sudo fdisk -l /dev/sdc`
Disk /dev/sdc: 1 GiB, 1073741824 bytes, 2097152 sectors
Disk model: VBOX HARDDISK   
Units: sectors of 1 * 512 = 512 bytes
Sector size (logical/physical): 512 bytes / 512 bytes
I/O size (minimum/optimal): 512 bytes / 512 bytes
Disklabel type: gpt
Disk identifier: 74B284CE-CC13-4901-8318-8374B9F04A92


El disco GPT muestra información que el MBR no tiene: un identificador de disco en forma de GUID (en lugar de un número de 32 bits), tipos de partición identificados por GUID y con nombre descriptivo (EFI System, Linux filesystem, Linux swap) en lugar de un código hexadecimal, un UUID único para cada partición y un nombre asignado a cada una (arranque, datos, intercambio). Además, GPT no necesita particiones extendidas ni lógicas, ya que admite hasta 128 particiones del mismo nivel, y no usa la columna Boot, propia del MBR.


Disco con la herramienta gráfica


4.

NAME   FSTYPE FSVER LABEL UUID                                 FSAVAIL FSUSE% MOUNTPOINTS
sdd                                                                           
└─sdd1 vfat   FAT16       557F-2E4B                             399.8M     0% /media/ingesis/557F-2E4B


Discos realizó en un solo paso la creación de cada partición, la asignación de su tipo, el formateo con el sistema de archivos elegido (ext4 o FAT) y la escritura de los cambios en el disco, operaciones que en la línea de comandos requieren fdisk (n, t, w) y mkfs por separado. Al montar, también creó el directorio de montaje y ejecutó el montaje. Las particiones quedaron montadas en /media/ingesis/, en un subdirectorio con el nombre o el UUID de cada partición.

Segunda parte: imagen de disco

1.

Salida de `sudo fdisk -l disco.img`

Disk disco.img: 256 MiB, 268435456 bytes, 524288 sectors
Units: sectors of 1 * 512 = 512 bytes
Sector size (logical/physical): 512 bytes / 512 bytes
I/O size (minimum/optimal): 512 bytes / 512 bytes
Disklabel type: gpt
Disk identifier: 78D16DBF-D479-4172-8968-68D86F008B36

Device      Start    End Sectors  Size Type
disco.img1   2048 206847  204800  100M Linux filesystem
disco.img2 206848 411647  204800  100M Linux filesystem


2.

Tabla del MBR de la imagen

000001be  00 00 02 00 ee ff ff ff  01 00 00 00 ff ff 07 00  |................|
000001ce  00 00 00 00 00 00 00 00  00 00 00 00 00 00 00 00  |................|
*
000001fe  55 aa                                             |U.|
00000200

El único descriptor en uso tiene tipo 0xEE (GPT protector), LBA inicial 1 y 524287 sectores (0x0007FFFF en little endian). La imagen de 256 MiB tiene 524288 sectores de 512 bytes, de modo que la partición protectora abarca todo el disco menos el sector 0, que contiene el propio MBR. Así las herramientas que solo conocen MBR ven el disco como ocupado y no sobrescriben la tabla GPT.

3.

Encabezado de la tabla: `hexdump -C -s 512 -n 92 disco.img`

00000200  45 46 49 20 50 41 52 54  00 00 01 00 5c 00 00 00  |EFI PART....\...|
00000210  ca 1e 8f 9e 00 00 00 00  01 00 00 00 00 00 00 00  |................|
00000220  ff ff 07 00 00 00 00 00  00 08 00 00 00 00 00 00  |................|
00000230  de ff 07 00 00 00 00 00  bf 6d d1 78 79 d4 72 41  |.........m.xy.rA|
00000240  89 68 68 d8 6f 00 8b 36  02 00 00 00 00 00 00 00  |.hh.o..6........|
00000250  80 00 00 00 80 00 00 00  31 2d 59 7e              |........1-Y~|
0000025c

La firma del encabezado es "EFI PART". El arreglo de descriptores comienza en el sector 2, contiene 128 descriptores y cada uno mide 128 bytes. El arreglo completo ocupa 128 × 128 = 16 384 bytes, es decir, 32 sectores de 512 bytes (sectores 2 a 33).

4.

Descriptores de partición de 128 bytes: `hexdump -C -s 1024 -n 256 disco.img`

00000400  af 3d c6 0f 83 84 72 47  8e 79 3d 69 d8 47 7d e4  |.=....rG.y=i.G}.|
00000410  2e 0b 3f 9e 7c f3 6a 49  a4 e5 6c 48 6d ad bc 2d  |..?.|.jI..lHm..-|
00000420  00 08 00 00 00 00 00 00  ff 27 03 00 00 00 00 00  |.........'......|
00000430  00 00 00 00 00 00 00 00  00 00 00 00 00 00 00 00  |................|
*
00000480  af 3d c6 0f 83 84 72 47  8e 79 3d 69 d8 47 7d e4  |.=....rG.y=i.G}.|
00000490  ef 35 2b 02 a0 35 a3 4e  bf f5 f7 6d 48 0a 5b 68  |.5+..5.N...mH.[h|
000004a0  00 28 03 00 00 00 00 00  ff 47 06 00 00 00 00 00  |.(.......G......|
000004b0  00 00 00 00 00 00 00 00  64 00 61 00 74 00 6f 00  |........d.a.t.o.|
000004c0  73 00 00 00 00 00 00 00  00 00 00 00 00 00 00 00  |s...............|
000004d0  00 00 00 00 00 00 00 00  00 00 00 00 00 00 00 00  |................|
*
00000500

El descriptor 2 tiene el GUID de tipo 0FC63DAF-8483-4772-8E79-3D69D8477DE4 (Linux filesystem), sector inicial 0x32800 = 206848 (bytes 32 a 39), sector final 0x647FF = 411647 (bytes 40 a 47) y el nombre "datos" codificado en UTF-16LE. Estos valores coinciden con los de fdisk -l, y la partición ocupa 204800 sectores, es decir, 100 MiB.

5. El nombre de la partición se almacena en UTF-16LE, con 2 bytes por carácter. Para las letras ASCII, el segundo byte es 0x00, que no es imprimible, y por eso hexdump -C lo muestra como un punto en la columna de texto. De ahí que "datos" aparezca como d.a.t.o.s. respectivamente.

6.

Primeros 16 bytes del ultimo sector de la imagen: `hexdump -C -s $(( (524288 - 1) * 512 )) -n 16 disco.img`

0ffffe00  45 46 49 20 50 41 52 54  00 00 01 00 5c 00 00 00  |EFI PART....\...|
0ffffe10

Los primeros 16 bytes del último sector son idénticos a los del sector 1: la firma "EFI PART", la revisión 1.0 y el tamaño de cabecera de 92 bytes. Ese sector contiene la cabecera GPT de respaldo, una copia de la cabecera primaria que permite recuperar la tabla si la del inicio del disco se daña.


7. 

Tabla MBR del disco con `sudo hexdump -C -s 446 -n 66 /dev/sdb`

000001be  00 20 21 00 83 5e 38 26  00 08 00 00 00 60 09 00  |. !..^8&.....`..|
000001ce  00 5e 39 26 0b dd 1e 3f  00 68 09 00 00 40 06 00  |.^9&...?.h...@..|
000001de  00 dd 1f 3f 05 8a 08 82  00 a8 0f 00 00 58 10 00  |...?.........X..|
000001ee  00 00 00 00 00 00 00 00  00 00 00 00 00 00 00 00  |................|
000001fe  55 aa                                             |U.|
00000200

Salida de `sudo fdisk -l /dev/sdb`

Disk /dev/sdb: 1 GiB, 1073741824 bytes, 2097152 sectors
Disk model: VBOX HARDDISK   
Units: sectors of 1 * 512 = 512 bytes
Sector size (logical/physical): 512 bytes / 512 bytes
I/O size (minimum/optimal): 512 bytes / 512 bytes
Disklabel type: dos
Disk identifier: 0x6bdb97ff

Device     Boot   Start     End Sectors  Size Id Type
/dev/sdb1          2048  616447  614400  300M 83 Linux
/dev/sdb2        616448 1026047  409600  200M  b W95 FAT32
/dev/sdb3       1026048 2097151 1071104  523M  5 Extended
/dev/sdb5       1028096 1437695  409600  200M 83 Linux


El descriptor de la partición 1 es 00 20 21 00 83 5e 38 26 00 08 00 00 00 60 09 00. El byte 4 vale 0x83 (Linux). El LBA inicial (bytes 8 a 11, little endian) es 0x00000800 = 2048 y el número de sectores (bytes 12 a 15) es 0x00096000 = 614400. Por tanto, la partición termina en el sector 2048 + 614400 − 1 = 616447 y mide 614400 × 512 bytes = 300 MiB. Estos valores coinciden con la fila de /dev/sdb1 en fdisk -l: Start 2048, End 616447, Sectors 614400, Size 300M, Id 83.


