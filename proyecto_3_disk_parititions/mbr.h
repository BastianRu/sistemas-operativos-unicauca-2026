/**
* @file
* @brief Definiciones para discos inicializados con esquema BR
*/

#ifndef MBR_H
#define MBR_H

#include <stdint.h>

/** @brief Tamano de un sector logico en bytes */
#define SECTOR_SIZE 512

/** @brief Boot sector signature */
#define MBR_SIGNATURE 0xAA55

/** @brief GPT Partition type - MBR */
#define MBR_TYPE_GPT 0xEE

/** @brief Unused partition table - MBR*/
#define MBR_TYPE_UNUSED 0x00

/** @brief Longitud maxima del texto para el tipo de particion */
#define TYPE_NAME_LEN 256

/** @brief Particion extendida CHS (contiene particiones logicas) */
#define MBR_TYPE_EXTENDED     0x05
/** @brief Particion extendida LBA */
#define MBR_TYPE_EXTENDED_LBA 0x0F
/** @brief Particion extendida de Linux */
#define MBR_TYPE_EXTENDED_LINUX 0x85

/** @brief Partition descriptor - MBR */
typedef struct {
	uint8_t boot_indicator; /*!< 0x80 = activa */
	uint8_t start_head; /*!< H inicial */
	uint8_t start_sector; /*!< S inicial (bits 0-5) y bits 8-9 de C (bits 6-7) */
	uint8_t start_cylinder; /*!< bits 0-7 de C inicial */
	uint8_t partition_type; /*!< Tipo de particion */
	uint8_t end_head; /*!< H final */
	uint8_t end_sector; /*!< S final y bits altos de C */
	uint8_t end_cylinder; /*!< bits 0-7 de C final */
	uint32_t starting_lba; /*!< Sector de inicio (LBA) */
	uint32_t size_in_lba; /*!< Tamano en sectores */
}__attribute__((packed)) mbr_partition_descriptor;

/** @brief Master Boot Record. */
typedef struct {
	uint8_t bootstrap_code[440]; /*!< Codigo de arranque */
	uint32_t disk_signature; /*!< Identificador del disco */
	uint16_t reserved; /*!< Sin uso */
	mbr_partition_descriptor partition_table[4]; /*!< Desplazamiento 446 */
	uint16_t signature; /*!< 0xAA55 */
}__attribute__((packed)) mbr;

_Static_assert(sizeof(mbr_partition_descriptor) == 16, "descriptor MBR != 16 bytes");
_Static_assert(sizeof(mbr) == SECTOR_SIZE, "MBR != 512 bytes");

/**
* @brief Checks if a partition type is an extended partition.
* @param type Partition type reported in MBR
* @return 1 if the partition is extended, 0 otherwise.
*/
int is_extended_partition(uint8_t type);

/**
* @brief Checks if a bootsector is a MBR.
* @param boot_record Bootsector read in memory]
* @return 1 If the bootsector is a Protective MBR, 0 otherwise.
*/
int is_mbr(mbr * boot_record);

/**
* @brief Text description of a MBR partition type
* @param type Partition type reported in MBR
* @param buf String buffer to store the text description
*/
void mbr_partition_type(unsigned char type, char buf[TYPE_NAME_LEN]);


#endif
