#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "decode.h"
#include "types.h"
#include "common.h"

Status read_and_validate_decode_args(char *argv[], DecodeInfo *decInfo)
{
    // argv[2] -> stego image, must be .bmp
    if (argv[2] == NULL)
    {
        printf("ERROR: Stego image not given\n");
        return e_failure;
    }

    char *ext = strrchr(argv[2], '.');
    if (ext == NULL || strcmp(ext, ".bmp") != 0)
    {
        printf("ERROR: Stego image must be a .bmp file\n");
        return e_failure;
    }
    decInfo->stego_image_fname = argv[2];

    // argv[3] -> optional output name (without extension)
    if (argv[3] != NULL)
    {
        // leave room for the extension and '\0'
        if (strlen(argv[3]) > MAX_OUTPUT_FNAME - MAX_FILE_SUFFIX - 1)
        {
            printf("ERROR: Output file name is too long\n");
            return e_failure;
        }
        strcpy(decInfo->output_fname, argv[3]);
    }
    else
    {
        strcpy(decInfo->output_fname, "decoded");   // default name
    }

    return e_success;
}

Status decode_open_files(DecodeInfo *decInfo)
{
    decInfo->fptr_stego_image = fopen(decInfo->stego_image_fname, "rb");
    if (decInfo->fptr_stego_image == NULL)
    {
        perror("fopen");
        fprintf(stderr, "ERROR: Unable to open file %s\n", decInfo->stego_image_fname);
        return e_failure;
    }
    return e_success;
}

/* Rebuild 1 character from the LSBs of 8 bytes (bit 0 first) */
char decode_lsb_to_byte(char *arr)
{
    unsigned char ch = 0;
    for (int i = 0; i < 8; i++)
    {
        ch = ch | ((arr[i] & 1) << i);
    }
    return ch;
}

/* Rebuild a 32-bit integer from the LSBs of 32 bytes (bit 0 first) */
int decode_lsb_to_int(char *arr)
{
    unsigned int num = 0;
    for (int i = 0; i < 32; i++)
    {
        num = num | ((unsigned int)(arr[i] & 1) << i);
    }
    return num;
}

/* Read 'size' characters from the image into str */
Status decode_image_to_string(char *str, int size, DecodeInfo *decInfo)
{
    char arr[8];
    for (int i = 0; i < size; i++)
    {
        if (fread(arr, 8, 1, decInfo->fptr_stego_image) != 1)
            return e_failure;
        str[i] = decode_lsb_to_byte(arr);
    }
    str[size] = '\0';
    return e_success;
}

Status decode_magic_string(DecodeInfo *decInfo)
{
    char str[10];
    int len = strlen(MAGIC_STRING);

    if (decode_image_to_string(str, len, decInfo) == e_failure)
        return e_failure;

    if (strcmp(str, MAGIC_STRING) == 0)
        return e_success;
    return e_failure;
}

Status decode_size_extn(DecodeInfo *decInfo)
{
    char arr[32];
    if (fread(arr, 32, 1, decInfo->fptr_stego_image) != 1)
        return e_failure;

    int size = decode_lsb_to_int(arr);
    if (size < 1 || size > MAX_FILE_SUFFIX)      // must fit in extn_output_file
    {
        printf("ERROR: Invalid extension size\n");
        return e_failure;
    }
    decInfo->size_output_file = size;   // temporary: holds the extension length
    return e_success;
}

Status decode_secret_file_extn(DecodeInfo *decInfo)
{
    int extn_size = decInfo->size_output_file;
    return decode_image_to_string(decInfo->extn_output_file, extn_size, decInfo);
}

Status decode_secret_file_size(DecodeInfo *decInfo)
{
    char arr[32];
    if (fread(arr, 32, 1, decInfo->fptr_stego_image) != 1)
        return e_failure;

    decInfo->size_output_file = decode_lsb_to_int(arr);
    return e_success;
}

Status decode_secret_file_data(DecodeInfo *decInfo)
{
    char arr[8];
    for (long i = 0; i < decInfo->size_output_file; i++)
    {
        if (fread(arr, 8, 1, decInfo->fptr_stego_image) != 1)
            return e_failure;
        char ch = decode_lsb_to_byte(arr);
        fwrite(&ch, 1, 1, decInfo->fptr_output);
    }
    return e_success;
}

Status do_decoding(DecodeInfo *decInfo)
{
    if (decode_open_files(decInfo) == e_failure)
    {
        printf("Open files is a failure\n");
        return e_failure;
    }

    // skip the 54-byte BMP header
    fseek(decInfo->fptr_stego_image, 54, SEEK_SET);

    if (decode_magic_string(decInfo) == e_failure)
    {
        printf("ERROR: This image has no hidden data (magic string not found)\n");
        return e_failure;
    }
    printf("Magic string found\n");

    if (decode_size_extn(decInfo) == e_failure)
        return e_failure;

    if (decode_secret_file_extn(decInfo) == e_failure)
        return e_failure;
    printf("Secret file extension: %s\n", decInfo->extn_output_file);

    if (decode_secret_file_size(decInfo) == e_failure)
        return e_failure;
    printf("Secret file size: %ld bytes\n", decInfo->size_output_file);

    // now the extension is known, build the output name and open it
    strcat(decInfo->output_fname, decInfo->extn_output_file);
    decInfo->fptr_output = fopen(decInfo->output_fname, "wb");
    if (decInfo->fptr_output == NULL)
    {
        perror("fopen");
        return e_failure;
    }

    if (decode_secret_file_data(decInfo) == e_failure)
    {
        printf("ERROR: Image ended before all data was read\n");
        return e_failure;
    }

    printf("Secret saved in %s\n", decInfo->output_fname);

    fclose(decInfo->fptr_stego_image);
    fclose(decInfo->fptr_output);
    return e_success;
}