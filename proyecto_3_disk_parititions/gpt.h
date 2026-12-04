/**
* @file
* @author Erwin Meza Vega <emezav@unicauca.edu.co>
* @brief Definiciones para discos inicializados con esquema GPT
* @copyright MIT License
*/

#ifndef GPT_H
#define GPT_H

#include "mbr.h"

/**
* @brief GUID
* @see https://uefi.org/specs/UEFI/2.10/Apx_A_GUID_and_Time_Formats.html
*/
typedef struct {
	unsigned int time_lo; /*!< Low field of the timestamp */
	unsigned short time_mid; /*!< Middle field of the timestamp */
	unsigned short time_hi_and_version; /*!< High field of the timestamp and version */
	unsigned char clock_seq_hi_and_reserved; /*!< High field of the clock sequence */
	unsigned char clock_seq_lo; /*!< Low field of the clock sequence */
	unsigned char node[6]; /*!< Spatially unique node identifier */
}__attribute__((packed))guid;

/** @brief Firma del encabezado GPT */
#define GPT_SIGNATURE "EFI PART"

/** @brief GPT Partition Table Header. */
typedef struct {
	char signature[8]; /*!< "EFI PART" */
	uint32_t revision; /*!< 0x00010000 = 1.0 */
	uint32_t header_size; /*!< Bytes usados del encabezado (92) */
	uint32_t header_crc32; /*!< CRC32 del encabezado */
	uint32_t reserved; /*!< Debe ser 0 */
	uint64_t my_lba; /*!< LBA de este encabezado */
	uint64_t alternate_lba; /*!< LBA del encabezado de respaldo */
	uint64_t first_usable_lba; /*!< Primer bloque usable para particiones */
	uint64_t last_usable_lba; /*!< Ultimo bloque usable para particiones */
	guid disk_guid; /*!< GUID del disco */
	uint64_t partition_entry_lba; /*!< Inicio del arreglo de descriptores */
	uint32_t number_of_partition_entries; /*!< Cantidad de descriptores */
	uint32_t size_of_partition_entry; /*!< Bytes por descriptor (128 * 2^n) */
	uint32_t partition_entry_array_crc32; /*!< CRC32 del arreglo */
	uint8_t reserved2[420]; /*!< Resto del sector */
}__attribute__((packed)) gpt_header;

/**
* @brief GPT Partition Entry
*/
typedef struct {
	guid partition_type_guid; /*!< Tipo de particion */
	guid unique_partition_guid; /*!< GUID unico de la particion */
	uint64_t starting_lba; /*!< Bloque inicial */
	uint64_t ending_lba; /*!< Bloque final (inclusive) */
	uint64_t attributes; /*!< Atributos */
	char partition_name[72]; /*!< Nombre en UTF-16LE */
}__attribute__((packed)) gpt_partition_descriptor;

_Static_assert(sizeof(guid) == 16, "GUID != 16 bytes");
_Static_assert(sizeof(gpt_header) == SECTOR_SIZE, "encabezado GPT != 512 bytes");
_Static_assert(sizeof(gpt_partition_descriptor) == 128, "descriptor GPT != 128 bytes");

/**
* @brief GPT Partition type
*/
typedef struct {
	const char * os; /*!< Operating system */
	const char * description; /*!< Description */
	const char * guid; /*!< GUID */
}gpt_partition_type;

/**
* @brief Text description of a GPT partition type
* @param guid_str GUID in text form (case is ignored)
* @return Matching entry, or NULL if the GUID is not in the table
*/
const gpt_partition_type* get_gpt_partition_type(char * guid_str);

/**
* @brief Decodes a two-byte encoded partition name
* @param name two-byte encoded partition name
*/
char * gpt_decode_partition_name(char name[72]);

/**
* @brief Checks if a bootsector is Protective MBR.
* @param boot_record Bootsector read in memory]
* @return 1 If the bootsector is a Protective MBR, 0 otherwise.
*/
int is_protective_mbr(mbr * boot_record);

/**
* @brief Checks if a GPT header is valid.
* @param hdr Pointer to the GPT header
* @return 1 of hdr is a valid GPT header, 0 otherwise.
*/
int is_valid_gpt_header(gpt_header * hdr);


/**
* @brief Checks if the GPT partition descriptor is null (not used)
* @param desc Descriptor
* @return 1 if the descriptor is null (partition_type_guid = 0), 0 otherwise.
*/
int is_null_descriptor(gpt_partition_descriptor * desc);


/**
* @brief Creates a human-readable representation of a GUID
* @param buf Buffer containing the GUID
* @return New string with the text representation of the GUID
*/
char * guid_to_str(guid * buf);

#endif
