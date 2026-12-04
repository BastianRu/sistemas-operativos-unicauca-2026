#!/usr/bin/env bash
# Pruebas de listpart sobre imagenes de disco (archivos), sin root.
# Referencia independiente: lo que reporta sfdisk -d de cada imagen.
set -u

LISTPART="$(cd "$(dirname "$0")/.." && pwd)/listpart"
SFDISK=$(command -v sfdisk || echo /usr/sbin/sfdisk)
DIR=$(mktemp -d)
trap '[ -n "${KEEP:-}" ] && echo "imagenes en $DIR" || rm -rf "$DIR"' EXIT
PASS=0
FAIL=0

check() {
	if eval "$2"; then
		PASS=$((PASS + 1)); echo "  ok    $1"
	else
		FAIL=$((FAIL + 1)); echo "  FALLA $1"
	fi
}

# Compara cada particion de sfdisk -d con una fila de listpart: inicio, fin y bytes
check_rows() {
	local img=$1 out=$2 numbered=$3 num start size prefix
	while read -r num start size; do
		prefix=""
		[ "$numbered" = yes ] && prefix="$num +"
		check "particion $num: inicio $start, fin $((start + size - 1)), $((size * 512)) bytes" \
			"grep -Eq '^ *$prefix$start +$((start + size - 1)) +$((size * 512)) ' '$out'"
	done < <("$SFDISK" -d "$img" | sed -n 's/^.*img\([0-9]*\) : start= *\([0-9]*\), size= *\([0-9]*\).*/\1 \2 \3/p')
}

new_image() {
	truncate -s "$2" "$DIR/$1"
	"$SFDISK" -q "$DIR/$1" > /dev/null
}

echo "MBR: tres primarias y una extendida con dos logicas"
new_image mbr.img 64M <<'EOF'
label: dos
start=2048, size=20480, type=83, bootable
start=22528, size=8192, type=7
start=30720, size=4096, type=c
start=34816, type=5
size=8192, type=82
type=83
EOF
"$LISTPART" "$DIR/mbr.img" > "$DIR/mbr.out"; code=$?
check "termina con codigo 0" "[ $code -eq 0 ]"
check "detecta MBR" "grep -q '^Disk initialized as MBR.' '$DIR/mbr.out'"
check_rows "$DIR/mbr.img" "$DIR/mbr.out" yes
check "6 particiones listadas" "[ \$(grep -cE '^ *[0-9]+ +[0-9]+ +[0-9]+ +[0-9]+ ' '$DIR/mbr.out') -eq 6 ]"
for t in 'Linux | GNU/Hurd' 'IFS/HPTS/NTFS/exFAT' 'FAT32 LBA' 'Extended partition' 'Linux SWAP space'; do
	check "tipo '$t'" "grep -qF '$t' '$DIR/mbr.out'"
done

echo "GPT: tipos conocidos, un GUID desconocido y una entrada vacia en medio"
new_image gpt.img 256M <<'EOF'
label: gpt
gpt.img1 : start=2048, size=65536, type=C12A7328-F81F-11D2-BA4B-00A0C93EC93B, name="EFI system partition"
gpt.img2 : size=32768, type=E3C9E316-0B5C-4DB8-817D-F92DF00215AE, name="Microsoft reserved partition"
gpt.img3 : size=131072, type=EBD0A0A2-B9E5-4433-87C0-68B6B72699C7, name="Basic data partition"
gpt.img5 : size=16384, type=12345678-1234-1234-1234-123456789ABC
gpt.img7 : type=0FC63DAF-8483-4772-8E79-3D69D8477DE4, name="particion-con-un-nombre-de-36-letras"
EOF
"$LISTPART" "$DIR/gpt.img" > "$DIR/gpt.out"; code=$?
check "termina con codigo 0" "[ $code -eq 0 ]"
check "detecta GPT" "grep -q '^Disk initialized as GPT.' '$DIR/gpt.out'"
check "MBR de proteccion" "grep -q 'GPT Protective MBR' '$DIR/gpt.out'"
check_rows "$DIR/gpt.img" "$DIR/gpt.out" no
for f in first-lba:First.usable.lba last-lba:Last.usable.lba label-id:Disk.GUID; do
	value=$("$SFDISK" -d "$DIR/gpt.img" | sed -n "s/^${f%%:*}: //p" | tr 'A-F' 'a-f')
	check "${f#*:} = $value" "grep -Eq '^${f#*:}: $value\$' '$DIR/gpt.out'"
done
for t in 'EFI System partition' 'Microsoft Reserved Partition (MSR)' 'Basic data partition' \
		'Linux filesystem data' '12345678-1234-1234-1234-123456789abc' 'particion-con-un-nombre-de-36-letras'; do
	check "aparece '$t'" "grep -qF '$t' '$DIR/gpt.out'"
done
check "sin bytes de basura en los nombres" "! LC_ALL=C grep -q '[^[:print:]]' '$DIR/gpt.out'"

echo "GPT de 3 TiB (archivo disperso): LBA de 64 bits"
new_image big.img 3T <<'EOF'
label: gpt
start=2048, size=2048, type=0FC63DAF-8483-4772-8E79-3D69D8477DE4
start=4294969344, size=4096, type=0657FD6D-A4AB-43C4-84E5-0933C84B4F4F
EOF
"$LISTPART" "$DIR/big.img" > "$DIR/big.out"; code=$?
check "termina con codigo 0" "[ $code -eq 0 ]"
check "MBR de proteccion topado en 0xFFFFFFFF" "grep -Eq '^ *1 +1 +4294967295 .*GPT Protective MBR' '$DIR/big.out'"
check_rows "$DIR/big.img" "$DIR/big.out" no

echo "Cadena de EBR en ciclo: debe terminar"
cp "$DIR/mbr.img" "$DIR/loop.img"
ext=$("$SFDISK" -d "$DIR/loop.img" | sed -n 's/^.*img4 : start= *\([0-9]*\).*/\1/p')
rel=$(od -An -tu4 -j $((ext * 512 + 446 + 16 + 8)) -N4 "$DIR/loop.img" | tr -d ' ')
# El segundo EBR apunta a si mismo como siguiente
printf "\\x$(printf %02x $((rel & 255)))\\x$(printf %02x $((rel >> 8 & 255)))\\x$(printf %02x $((rel >> 16 & 255)))\\x$(printf %02x $((rel >> 24)))" |
	dd of="$DIR/loop.img" bs=1 seek=$(((ext + rel) * 512 + 446 + 16 + 8)) conv=notrunc status=none
printf '\x05' | dd of="$DIR/loop.img" bs=1 seek=$(((ext + rel) * 512 + 446 + 16 + 4)) conv=notrunc status=none
timeout 5 "$LISTPART" "$DIR/loop.img" > "$DIR/loop.out"; code=$?
check "termina (codigo $code)" "[ $code -eq 0 ]"

echo "Errores"
truncate -s 1M "$DIR/blank.img"
"$LISTPART" "$DIR/blank.img" > /dev/null 2> "$DIR/err"; code=$?
check "disco sin inicializar: codigo 1" "[ $code -eq 1 ] && grep -q 'not initialized' '$DIR/err'"
head -c 1024 "$DIR/gpt.img" > "$DIR/cut.img"
"$LISTPART" "$DIR/cut.img" > /dev/null 2> "$DIR/err"; code=$?
check "GPT truncado: codigo 1" "[ $code -eq 1 ] && grep -q 'past the end' '$DIR/err'"
"$LISTPART" "$DIR/no-existe.img" > /dev/null 2> "$DIR/err"; code=$?
check "ruta inexistente: codigo 1" "[ $code -eq 1 ] && grep -q 'No such file' '$DIR/err'"
"$LISTPART" > /dev/null 2>&1; code=$?
check "sin argumentos: codigo 1" "[ $code -eq 1 ]"

echo "Solo lectura"
chmod 444 "$DIR"/mbr.img "$DIR"/gpt.img
before=$(sha256sum "$DIR"/mbr.img "$DIR"/gpt.img)
"$LISTPART" "$DIR/mbr.img" > /dev/null && "$LISTPART" "$DIR/gpt.img" > /dev/null; code=$?
check "abre imagenes de solo lectura" "[ $code -eq 0 ]"
check "las imagenes no cambian" "[ \"\$before\" = \"\$(sha256sum '$DIR'/mbr.img '$DIR'/gpt.img)\" ]"

echo
echo "$PASS correctas, $FAIL fallidas"
[ "$FAIL" -eq 0 ]
