#ifndef DECODE_H
#define DECODE_H

#include <stdio.h>
#include "types.h" // Contains user defined types

/*
 * Structure to store information required for
 * decoding the secret file from the stego image
 * Info about output and intermediate data is
 * also stored
 */
#ifndef MAX_FILE_SUFFIX
#define MAX_FILE_SUFFIX 5         // longest extension, e.g. ".html"
#endif

#define MAX_OUTPUT_FNAME 100       // longest output file name

typedef struct _DecodeInfo
{
    /* Stego Image info */
    char *stego_image_fname;
    FILE *fptr_stego_image;

    /* Output (secret) file info */
    char output_fname[MAX_OUTPUT_FNAME];
    FILE *fptr_output;
    char extn_output_file[MAX_FILE_SUFFIX + 1];   // +1 for '\0'
    long size_output_file;

} DecodeInfo;


/* Decoding function prototype */

/* Read and validate Decode args from argv */
Status read_and_validate_decode_args(char *argv[], DecodeInfo *decInfo);

/* Perform the decoding */
Status do_decoding(DecodeInfo *decInfo);

/* Get File pointer for the stego image */
Status decode_open_files(DecodeInfo *decInfo);

/* Check the magic string */
Status decode_magic_string(DecodeInfo *decInfo);

/* Decode secret file extension size */
Status decode_size_extn(DecodeInfo *decInfo);

/* Decode secret file extension */
Status decode_secret_file_extn(DecodeInfo *decInfo);

/* Decode secret file size */
Status decode_secret_file_size(DecodeInfo *decInfo);

/* Decode secret file data and write it to the output file */
Status decode_secret_file_data(DecodeInfo *decInfo);

/* Read 'size' characters from the image into str */
Status decode_image_to_string(char *str, int size, DecodeInfo *decInfo);

/* Rebuild one character from the LSBs of 8 image bytes */
char decode_lsb_to_byte(char *arr);

/* Rebuild an integer from the LSBs of 32 image bytes */
int decode_lsb_to_int(char *arr);

#endif