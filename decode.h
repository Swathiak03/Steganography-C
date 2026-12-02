#ifndef DECODE_H
#define DECODE_H

#include <stdio.h>
#include "types.h"

typedef struct _DecodeInfo
{
    char dest_fname[20];
    FILE *fptr_dest;

    char *stego_fname;
    FILE *fptr_stego;

} DecodeInfo;

/* Decode function prototypes */

Status skip_bmp_header(FILE *fptr_stego);

Status read_and_validate_decode_args(char *argv[], DecodeInfo *decInfo);

Status do_decoding(DecodeInfo *decInfo);

Status decode_magic_string(FILE *fptr_stego, char *magic_string);

Status decode_extn(FILE *fptr_stego, char *extn);

Status decode_secret_file_size(FILE *fptr_stego, int *file_size);

Status decode_secret_data(FILE *fptr_stego, FILE *fptr_dest, int file_size);

char lsb_to_byte(char *buffer);

int lsb_to_size(char *buffer);

#endif