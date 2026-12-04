/**
 * @file
 * @author Erwin Meza Vega <emezav@unicauca.edu.co>
 * @brief Listar particiones de discos duros MBR/GPT
 * @copyright MIT License
*/

#include <fcntl.h>
#include <inttypes.h>
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include "mbr.h"
#include "gpt.h"

/** @brief Limite de EBR a recorrer, por si la cadena esta danada y forma un ciclo */
#define MAX_LOGICAL_PARTITIONS 128

/**
* @brief Hex dumps a buffer
* @param buf Pointer to buffer
* @param size Buffer size
*/
void hex_dump(char * buf, size_t size);

/**
* @brief ASCII dumps a buffer
* @param buf Pointer to buffer
* @param size Buffer size
*/
void ascii_dump(char * buf, size_t size);

/**
* @brief Reads one 512-byte sector from the disk
* @param disk Device path
* @param lba Sector number
* @param buf Buffer to store the sector
* @return 0 on success, -1 on error
*/
int read_lba_sector(char * disk, unsigned long long lba, char buf[512]);

/**
* @brief Prints the MBR partition table, including logical partitions
* @param disk Device path
* @param boot_record MBR read from LBA 0
*/
static void print_mbr_table(char * disk, mbr * boot_record);

/**
* @brief Prints the GPT header and its partition table
* @param disk Device path
* @param hdr GPT header read from LBA 1
* @return 0 on success, -1 on error
*/
static int print_gpt(char * disk, gpt_header * hdr);


/**
* @brief Prints the partition scheme and partition table of a disk
* @param argc Argument count
* @param argv argv[1] is the device path
* @return EXIT_SUCCESS, or EXIT_FAILURE on error
*/
int main(int argc, char *argv[]) {
	mbr boot_record;
	gpt_header hdr;

	if (argc != 2) {
		fprintf(stderr, "Usage: %s DEVICE\n", argv[0]);
		return EXIT_FAILURE;
	}
	char * disk = argv[1];

	if (read_lba_sector(disk, 0, (char *)&boot_record) != 0) {
		return EXIT_FAILURE;
	}
	if (!is_mbr(&boot_record)) {
		fprintf(stderr, "%s: no boot signature, the disk is not initialized\n", disk);
		return EXIT_FAILURE;
	}

	if (is_protective_mbr(&boot_record)) {
		if (read_lba_sector(disk, 1, (char *)&hdr) == 0 && is_valid_gpt_header(&hdr)) {
			printf("Disk initialized as GPT.\n");
			print_mbr_table(disk, &boot_record);
			return print_gpt(disk, &hdr) == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
		}
		fprintf(stderr, "%s: protective MBR without a valid GPT header\n", disk);
	}

	printf("Disk initialized as MBR.\n");
	print_mbr_table(disk, &boot_record);
	return EXIT_SUCCESS;
}


int read_lba_sector(char * disk, unsigned long long lba, char buf[512]) {
	if (lba > (unsigned long long)INT64_MAX / SECTOR_SIZE) {
		fprintf(stderr, "%s: LBA %llu out of range\n", disk, lba);
		return -1;
	}

	/* O_RDONLY: el programa nunca puede escribir en el dispositivo */
	int fd = open(disk, O_RDONLY);
	if (fd < 0) {
		perror(disk);
		return -1;
	}

	off_t offset = (off_t)(lba * SECTOR_SIZE);
	size_t total = 0;
	while (total < SECTOR_SIZE) {
		ssize_t n = pread(fd, buf + total, SECTOR_SIZE - total, offset + (off_t)total);
		if (n < 0) {
			perror(disk);
			close(fd);
			return -1;
		}
		if (n == 0) {
			fprintf(stderr, "%s: LBA %llu is past the end of the device\n", disk, lba);
			close(fd);
			return -1;
		}
		total += (size_t)n;
	}

	close(fd);
	return 0;
}


/**
* @brief Prints one row of the MBR table
* @param number Partition number
* @param start First sector
* @param sectors Size in sectors
* @param type Partition type
*/
static void print_mbr_row(int number, uint64_t start, uint64_t sectors, uint8_t type) {
	char type_name[TYPE_NAME_LEN];
	uint64_t end = sectors > 0 ? start + sectors - 1 : start;

	mbr_partition_type(type, type_name);
	printf("%3d %12" PRIu64 " %12" PRIu64 " %15" PRIu64 " %s\n",
			number, start, end, sectors * SECTOR_SIZE, type_name);
}

/**
* @brief Walks the EBR chain of an extended partition
* @param disk Device path
* @param extended_start First sector of the extended partition (first EBR)
* @param number Next partition number (logical partitions start at 5)
*/
static void print_logical_partitions(char * disk, uint64_t extended_start, int number) {
	mbr ebr;
	uint64_t ebr_lba = extended_start;

	for (int i = 0; i < MAX_LOGICAL_PARTITIONS; i++) {
		if (read_lba_sector(disk, ebr_lba, (char *)&ebr) != 0 || !is_mbr(&ebr)) {
			return;
		}
		mbr_partition_descriptor * logical = &ebr.partition_table[0];
		mbr_partition_descriptor * next = &ebr.partition_table[1];

		/* Inicio de la logica: relativo a su propio EBR */
		if (logical->partition_type != MBR_TYPE_UNUSED) {
			print_mbr_row(number++, ebr_lba + logical->starting_lba,
					logical->size_in_lba, logical->partition_type);
		}

		/* Siguiente EBR: relativo al inicio de la extendida */
		if (next->partition_type == MBR_TYPE_UNUSED || next->starting_lba == 0) {
			return;
		}
		ebr_lba = extended_start + next->starting_lba;
	}
}

static void print_mbr_table(char * disk, mbr * boot_record) {
	int64_t extended_start = -1;

	printf("MBR Partition Table\n");
	printf("  # Start LBA    End LBA      Size            Type\n");
	printf("--- ------------ ------------ --------------- ----------------------------------------\n");

	for (int i = 0; i < 4; i++) {
		mbr_partition_descriptor * part = &boot_record->partition_table[i];
		if (part->partition_type == MBR_TYPE_UNUSED) {
			continue;
		}
		print_mbr_row(i + 1, part->starting_lba, part->size_in_lba, part->partition_type);
		if (extended_start < 0 && is_extended_partition(part->partition_type)) {
			extended_start = part->starting_lba;
		}
	}
	if (extended_start >= 0) {
		print_logical_partitions(disk, (uint64_t)extended_start, 5);
	}

	printf("--- ------------ ------------ --------------- ----------------------------------------\n");
}

static int print_gpt(char * disk, gpt_header * hdr) {
	uint32_t entry_size = hdr->size_of_partition_entry;
	uint64_t entries_bytes = (uint64_t)hdr->number_of_partition_entries * entry_size;
	char * disk_guid = guid_to_str(&hdr->disk_guid);

	printf("GPT header\n");
	printf("Revision: 0x%" PRIx32 "\n", hdr->revision);
	printf("First usable lba: %" PRIu64 "\n", hdr->first_usable_lba);
	printf("Last usable lba: %" PRIu64 "\n", hdr->last_usable_lba);
	printf("Disk GUID: %s\n", disk_guid);
	printf("Partition entry LBA: %" PRIu64 "\n", hdr->partition_entry_lba);
	printf("Number of partition entries: %" PRIu32 "\n", hdr->number_of_partition_entries);
	printf("Size of a partition entry: %" PRIu32 "\n", entry_size);
	printf("Total of partition table entries sectors: %" PRIu64 "\n",
			(entries_bytes + SECTOR_SIZE - 1) / SECTOR_SIZE);
	printf("Size of a partition descriptor: %zu\n", sizeof(gpt_partition_descriptor));
	free(disk_guid);

	/* UEFI exige 128 * 2^n bytes: asi ningun descriptor cruza dos sectores */
	if (entry_size < sizeof(gpt_partition_descriptor) || (entry_size & (entry_size - 1)) != 0) {
		fprintf(stderr, "%s: invalid partition entry size %" PRIu32 "\n", disk, entry_size);
		return -1;
	}

	printf("Start LBA    End LBA      Size            Type                                     Partition name\n");
	printf("------------ ------------ --------------- ---------------------------------------- ------------------------------------\n");

	char sector[SECTOR_SIZE];
	uint64_t loaded_lba = UINT64_MAX;
	for (uint32_t i = 0; i < hdr->number_of_partition_entries; i++) {
		uint64_t offset = (uint64_t)i * entry_size;
		uint64_t lba = hdr->partition_entry_lba + offset / SECTOR_SIZE;

		/* Cuatro descriptores por sector: se lee cada sector una sola vez */
		if (lba != loaded_lba) {
			if (read_lba_sector(disk, lba, sector) != 0) {
				return -1;
			}
			loaded_lba = lba;
		}
		gpt_partition_descriptor * desc = (gpt_partition_descriptor *)(sector + offset % SECTOR_SIZE);
		if (is_null_descriptor(desc)) {
			continue;
		}

		uint64_t start = desc->starting_lba;
		uint64_t end = desc->ending_lba;
		uint64_t size = end >= start ? (end - start + 1) * SECTOR_SIZE : 0;
		char * type_guid = guid_to_str(&desc->partition_type_guid);
		const gpt_partition_type * type = get_gpt_partition_type(type_guid);
		char * name = gpt_decode_partition_name(desc->partition_name);

		printf("%12" PRIu64 " %12" PRIu64 " %15" PRIu64 " %-40s %s\n",
				start, end, size, type != NULL ? type->description : type_guid, name);
		free(type_guid);
		free(name);
	}

	printf("------------ ------------ --------------- ---------------------------------------- ------------------------------------\n");
	return 0;
}


void ascii_dump(char * buf, size_t size) {
	for (size_t i = 0; i < size; i++) {
		if (buf[i] >= 0x20 && buf[i] < 0x7F) {
			printf("%c", buf[i]);
		}else {
			printf(".");
		}
	}
}

void hex_dump(char * buf, size_t size) {
	int cols;
	cols = 0;
	for (size_t i=0; i < size; i++) {
		printf("%02x ", buf[i] & 0xff);
		if (++cols % 16 == 0) {
			ascii_dump(&buf[cols - 16], 16);
			printf("\n");
		}
	}
}
