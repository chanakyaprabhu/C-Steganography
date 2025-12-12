#include <stdio.h>
#include <string.h>
#include "decode.h"
#include "types.h"
#include "common.h"

/* 
 * Open stego image file for decoding
 */
Status decode_open_files(DecodeInfo *decinfo){
    decinfo->fptr_stego_image = fopen(decinfo->stego_image_fname, "rb");
    if (decinfo->fptr_stego_image == NULL){
        perror("fopen");
        fprintf(stderr, "Error: Unable to open the file %s\n", decinfo->stego_image_fname);
        return e_failure;
    }
    return e_success;
}

/* 
 * Decode 1 byte from 8 bytes (LSB of each byte)
 * image_buffer: contains 8 bytes read from the image
 */
Status decode_byte_from_lsb(char *data, char *image_buffer)
{
    char ch = 0;

    for (int i = 0; i < 8; i++)
    {
        // Shift left and take LSB of next byte
        ch = (ch << 1) | (image_buffer[i] & 1);
    }

    *data = ch;
    return e_success;
}

/* 
 * Read next N bytes from image into image_data buffer
 */
Status decode_data_from_image(int size, FILE *fptr_stego_image, DecodeInfo *decInfo)
{
    fread(decInfo->image_data, 1, size, fptr_stego_image);
    return e_success;
}

/* 
 * Validate decode command line arguments
 * Required format: ./a.out -d <stego.bmp>
 */
Status read_and_validate_decode_args(int argc, char **argv, DecodeInfo *decInfo)
{
    if (argc < 3)
    {
        printf("Usage: ./a.out -d stego.bmp\n");
        return e_failure;
    }

    decInfo->stego_image_fname = argv[2];   // input stego image
    decInfo->secret_fname = NULL;           // output file created later
    return e_success;
}

/* 
 * Decode magic string (#*) from image  
 * Helps validate whether the BMP is encoded or not
 */
Status decode_magic_string(DecodeInfo *decInfo)
{
    char decoded[3];
    char ch;

    for (int i = 0; i < 2; i++)
    {
        // Read 8 bytes and decode 1 character
        fread(decInfo->image_data, 1, 8, decInfo->fptr_stego_image);
        decode_byte_from_lsb(&ch, decInfo->image_data);
        decoded[i] = ch;
    }

    decoded[2] = '\0';

    // Check if magic string matches "#*"
    if (strcmp(decoded, "#*") != 0)
    {
        printf("Magic string mismatch! Not a valid encoded image.\n");
        return e_failure;
    }

    return e_success;
}

/* 
 * Decode secret file extension (like .txt)
 * Extension encoded in 4 characters (".txt")
 */
Status decode_secret_file_extn(char *file_ext, DecodeInfo *decInfo)
{
    char buffer[8];

    for (int i = 0; i < 4; i++)
    {
        fread(buffer, 1, 8, decInfo->fptr_stego_image);
        decode_byte_from_lsb(&file_ext[i], buffer);
    }

    file_ext[4] = '\0';
    return e_success;
}

/* 
 * Decode secret file size (int = 4 bytes)
 */
Status decode_secret_file_size(DecodeInfo *decInfo)
{
    char ch;
    int size = 0;

    for (int i = 0; i < 4; i++)
    {
        fread(decInfo->image_data, 1, 8, decInfo->fptr_stego_image);
        decode_byte_from_lsb(&ch, decInfo->image_data);

        // Reconstruct size integer
        size = (size << 8) | (unsigned char)ch;
    }

    decInfo->secret_file_size = size;
    return e_success;
}

/* 
 * Decode secret file actual data
 * Each byte encoded using 8 LSBs
 */
Status decode_secret_file_data(DecodeInfo *decInfo)
{
    char ch;

    for (int i = 0; i < decInfo->secret_file_size; i++)
    {
        fread(decInfo->image_data, 1, 8, decInfo->fptr_stego_image);
        decode_byte_from_lsb(&ch, decInfo->image_data);

        // Write decoded byte into output file
        fputc(ch, decInfo->fptr_secret);
    }

    return e_success;
}

/* 
 * Main decoding controller 
 * Steps:
 *   1. Open stego image
 *   2. Skip BMP header
 *   3. Decode magic string
 *   4. Decode extension
 *   5. Create output file
 *   6. Decode size & data
 */
Status do_decoding(DecodeInfo *decInfo)
{
    char file_ext[10];

    // Open stego image
    if (decode_open_files(decInfo) == e_failure)
        return e_failure;

    // BMP header is always 54 bytes
    fseek(decInfo->fptr_stego_image, 54, SEEK_SET);

    // Decode and verify magic string
    if (decode_magic_string(decInfo) == e_failure)
        return e_failure;

    // Decode file extension
    if (decode_secret_file_extn(file_ext, decInfo) == e_failure)
        return e_failure;

    // Prepare output file name such as "decoded.txt"
    char output_file[50] = "decoded";
    strcat(output_file, file_ext);

    // Open output file for writing decoded data
    decInfo->fptr_secret = fopen(output_file, "wb");
    if (decInfo->fptr_secret == NULL)
    {
        printf("Unable to create output file\n");
        return e_failure;
    }

    // Decode file size
    if (decode_secret_file_size(decInfo) == e_failure)
        return e_failure;

    // Decode entire secret data
    if (decode_secret_file_data(decInfo) == e_failure)
        return e_failure;
     printf("Decoding done successfully");
    return e_success;
}
