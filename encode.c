#include <stdio.h>
#include "encode.h"
#include "types.h"
#include "common.h"


/* Function Definitions */

/* 
 * Get image size for BMP
 * Reads width & height from BMP header
 * width stored at offset 18, height right after it
 * Returns capacity = width * height * 3 (since 3 bytes per pixel)
 */
uint get_image_size_for_bmp(FILE *fptr_image)
{
    uint width, height;

    // Move file pointer to width position in BMP header
    fseek(fptr_image, 18, SEEK_SET);

    // Read width (4 bytes)
    fread(&width, sizeof(int), 1, fptr_image);
    printf("width = %u\n", width);

    // Read height (4 bytes)
    fread(&height, sizeof(int), 1, fptr_image);
    printf("height = %u\n", height);

    // BMP has 3 bytes per pixel (RGB)
    return width * height * 3;
}


/*
 * Open all required files:
 *  - Source BMP (read binary)
 *  - Secret file to encode (read binary)
 *  - Output stego BMP (write binary)
 */
Status open_files(EncodeInfo *encInfo)
{
    // Open source BMP image
    encInfo->fptr_src_image = fopen(encInfo->src_image_fname, "rb");
    if (encInfo->fptr_src_image == NULL)
    {
        perror("fopen...");
        fprintf(stderr, "ERROR: Unable to open file %s\n", encInfo->src_image_fname);
        return e_failure;
    }

    // Open secret file
    encInfo->fptr_secret = fopen(encInfo->secret_fname, "rb");
    if (encInfo->fptr_secret == NULL)
    {
        perror("fopen");
        fprintf(stderr, "ERROR: Unable to open file %s\n", encInfo->secret_fname);
        return e_failure;
    }

    // Open output stego image (binary write)
    encInfo->fptr_stego_image = fopen(encInfo->stego_image_fname, "wb");
    if (encInfo->fptr_stego_image == NULL)
    {
        perror("fopen");
        fprintf(stderr, "ERROR: Unable to open file %s\n", encInfo->stego_image_fname);
        return e_failure;
    }

    return e_success;
}


/*
 * Main encoding function:
 * 1. Open all files
 * 2. Check capacity of source BMP
 * 3. Copy BMP header
 * 4. Encode:
 *      - Magic string
 *      - File extension
 *      - File size
 *      - Actual secret data
 * 5. Copy remaining pixels
 */
Status do_encoding(EncodeInfo *encInfo)
{
    // Open input/output files
    if (open_files(encInfo) == e_failure)
    {
        printf("error1\n");
        return 1;
    }
    printf("successfully validated and opened files\n");

    // Check if source BMP has enough space to store secret data
    if (check_capacity(encInfo) == e_failure)
    {
        printf("space not enough\n");
        return 1;
    }
    printf("fine to add data\n");

    // Copy 54-byte BMP header to output file
    if (copy_bmp_header(encInfo->fptr_src_image, encInfo->fptr_stego_image) == e_failure)
    {
        printf("header not copied\n");
        return 1;
    }
    printf("header successfully copied\n");

    // Encode magic string "#*"
    encode_magic_string(MAGIC_STRING, encInfo);

    // Encode file extension ".txt"
    encode_secret_file_extn(".txt", encInfo);

    // Find size of secret file
    fseek(encInfo->fptr_secret, 0, SEEK_END);
    encInfo->size_secret_file = ftell(encInfo->fptr_secret);
    rewind(encInfo->fptr_secret);

    // Encode secret file size (4 bytes)
    if (encode_secret_file_size(encInfo->size_secret_file, encInfo) == e_failure)
    {
        printf("secret file size not encoded\n");
        return 1;
    }

    // Encode actual secret file contents byte-by-byte
    if (encode_secret_file_data(encInfo) == e_failure)
    {
        printf("secret file data not encoded\n");
        return 1;
    }

    // Copy the remaining image data after encoding
    if (copy_remaining_img_data(encInfo->fptr_src_image, encInfo->fptr_stego_image) == e_failure)
    {
        printf("copy failed\n");
        return 1;
    }

    return e_success;
}
