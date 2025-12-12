#include <stdio.h>
#include <string.h>
#include "encode.h"
#include "types.h"
#define MAGIC_STRING "#*"
#include "decode.h"

int main(int argc,char *argv[])
{
    EncodeInfo encInfo;      // Structure for encoding info
    DecodeInfo decInfo;      // Structure for decoding info
    uint img_size;

    // If no argument is provided, show usage
    if (argc < 2) {
        printf("Usage: %s -e <src.bmp> <secret.txt> <out.bmp>  OR  %s -d <stego.bmp>\n", argv[0], argv[0]);
        return e_failure;
    }

    // For encoding, 5th argument is output file
    encInfo.stego_image_fname = argv[4];

    // Check operation (encode or decode)
    int result = check_operation_type(argv);

    if(result == e_encode){
        printf("You have chosen encoding\n");

        // Validate encode arguments
        if(read_and_validate_encode_args(argv, &encInfo) == e_failure){
            printf("eroor\n");
            return 1;
        }

        // Perform encoding
        do_encoding(&encInfo);

    } else if(result == e_decode){
        printf("You have chosen decoding\n");

        // Validate decode arguments
        if(read_and_validate_decode_args(argc, argv, &decInfo) == e_failure){
            printf("error\n");
            return 1;
        }

        // Perform decoding
        do_decoding(&decInfo);

    } else {
        printf("invalid use -d or -e");
    }
}


// Check whether user passed "-e" or "-d"
OperationType check_operation_type(char *s[]){
    if(strcmp(s[1], "-e") == 0) return e_encode;
    else if(strcmp(s[1], "-d") == 0) return e_decode;
    else return e_unsupported;
}


// Validate encoding arguments (.bmp, .txt, stego output)
Status read_and_validate_encode_args(char *argv[], EncodeInfo *encInfo)
{
    char *temp;

    // Check if src image is .bmp
    temp = strstr(argv[2], ".bmp");
    if (temp != NULL && strcmp(temp, ".bmp") == 0)
    {
        encInfo->src_image_fname = argv[2];
    }
    else
    {
        printf("Please provide valid extensions\n");
        return e_failure;
    }

    // Check if secret file is .txt
    temp = strstr(argv[3], ".txt");
    if (temp != NULL && strcmp(temp, ".txt") == 0)
    {
        encInfo->secret_fname = argv[3];
    }
    else
    {
        printf("Please provide secret message\n");
        return e_failure;
    }

    // Stego output filename
    if (argv[4] != NULL)
    {
        encInfo->stego_image_fname = argv[4];
    }

    return e_success;
}



// Check whether image has enough capacity to embed secret data
Status check_capacity(EncodeInfo *encInfo){
  uint c = get_image_size_for_bmp(encInfo->fptr_src_image);

  fseek(encInfo->fptr_secret, 0, SEEK_END);
  encInfo->size_secret_file = ftell(encInfo->fptr_secret);
  rewind(encInfo->fptr_secret);

  // Check minimum required bits
  if(c > (54 + (2 + 4 + 4 + 4 + (encInfo->size_secret_file)*8))){
    return e_success;
  }
  return e_failure;
}


// Copy BMP header (first 54 bytes)
Status copy_bmp_header(FILE *fptr_src_image, FILE *fptr_dest_image){
     fseek(fptr_src_image, 0, SEEK_SET);
     char arr[54];

     if(fread(arr, 1, 54, fptr_src_image) != 54) return e_failure;
     if(fwrite(arr, 1, 54, fptr_dest_image) != 54) return e_failure;

     return e_success;
}


// Store 1 byte into 8 LSB bits of image
Status encode_byte_to_lsb(char data,char *image_buffer){
  for(int i=0;i<8;i++){
        int bit = (data >> (7 - i)) & 0x1; 
        image_buffer[i] = (image_buffer[i] & ~1) | bit;
  }
  return e_success;
}


// Encode magic string "#*"
Status encode_magic_string(const char *magic_string, EncodeInfo *encInfo){
  int n = strlen(magic_string);
  char buffer[8];

  for(int i = 0; magic_string[i] != '\0'; i++){
    fread(buffer, 1, 8, encInfo->fptr_src_image);
    encode_byte_to_lsb(magic_string[i], buffer);
    fwrite(buffer, 1, 8, encInfo->fptr_stego_image);
  }

  return e_success;
}


// Encode secret file extension
Status encode_secret_file_extn(const char *file_extn, EncodeInfo *encInfo){
  char fileext[8];

  for(int i = 0; file_extn[i] != '\0'; i++){
    fread(fileext, 1, 8, encInfo->fptr_src_image);
    encode_byte_to_lsb(file_extn[i], fileext);
    fwrite(fileext, 1, 8, encInfo->fptr_stego_image);
  }

  return e_success;
}


// Encode secret file size (32 bits)
Status encode_secret_file_size(long file_size, EncodeInfo *encInfo)
{
    char ch;

    for (int i = 31; i >= 0; i--)
    {
        fread(&ch, 1, 1, encInfo->fptr_src_image);

        char bit = (file_size >> i) & 1;

        ch = (ch & 0xFE) | bit;

        fwrite(&ch, 1, 1, encInfo->fptr_stego_image);
    }
    return e_success;
}


// Encode secret file data
Status encode_secret_file_data(EncodeInfo *encInfo){
  char buffer[encInfo->size_secret_file];

  fseek(encInfo->fptr_secret, 0, SEEK_SET);
  fread(buffer, encInfo->size_secret_file, 1, encInfo->fptr_secret);

  encode_data_to_image(buffer, strlen(buffer), encInfo->fptr_src_image, encInfo->fptr_stego_image);

  return e_success;
}


// Copy all remaining bytes from original BMP to stego BMP
Status copy_remaining_img_data(FILE *fptr_src, FILE *fptr_dest){
  char ch;
  
  while(fread(&ch, 1, 1, fptr_src) > 0){
       fwrite(&ch, 1, 1, fptr_dest);
  }
  return e_success;
}


// Encode N bytes into image
Status encode_data_to_image(char *data, int size, FILE *fptr_src_image, FILE *fptr_stego_image){
  char buffer[8];

  for(int i = 0; i < size; i++){
    fread(buffer, 1, 8, fptr_src_image);
    encode_byte_to_lsb(data[i], buffer);
    fwrite(buffer, 1, 8, fptr_stego_image);
  }
}
