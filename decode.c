#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <stdlib.h>

#include "decode.h"
#include "common.h"

Status read_and_validate_decode_args(char *argv[], DecodeInfo *decInfo)
{
    if (argv[2] == NULL)
    {
        printf(".bmp file not passed\n");
        return e_failure;
    }

    if (strstr(argv[2], ".bmp") == NULL)
    {
        printf("Invalid image file name\n");
        return e_failure;
    }

    decInfo->stego_fname = argv[2];

    if (argv[3] == NULL)
    {
        strcpy(decInfo->dest_fname, "output");
    }
    else
    {
        strcpy(decInfo->dest_fname, argv[3]);
    }

    return e_success;
}


Status do_decoding(DecodeInfo *decInfo)
{
    printf("## Decoding procedure started ##\n");
    sleep(1);

    printf("INFO: Opening required files\n");
    sleep(1);

    decInfo->fptr_stego = fopen(decInfo->stego_fname, "rb");

    if (decInfo->fptr_stego == NULL)
    {
        printf("File opening failed\n");
        return e_failure;
    }
    else
    {
        printf("INFO: Opened stego.bmp\n");
    }

    sleep(1);

    /* Skip BMP header */
    if (skip_bmp_header(decInfo->fptr_stego) == e_failure)
    {
        fclose(decInfo->fptr_stego);
        return e_failure;
    }

    /* Decode magic string */
    printf("INFO: Decoding magic string signature\n");
    sleep(1);

    char magic_string[50];

    if (decode_magic_string(decInfo->fptr_stego,magic_string) == e_failure)
    {
        printf("Magic string decode failed\n");
        fclose(decInfo->fptr_stego);
        return e_failure;
    }

    /* Get magic string from user */
    char user_magic_string[50];

    printf("Enter magic string:");
    scanf("%s", user_magic_string);

    if (strcmp(user_magic_string, magic_string) != 0)
    {
        printf("Invalid magic string\n");
        fclose(decInfo->fptr_stego);
        return e_failure;
    }

    printf("INFO: Done\n");
    sleep(1);

    /* Decode secret file extension */

    printf("INFO: Decoding output file extension\n");
    sleep(1);

    char extn[10];

    /*
     * Current encoder stores .txt directly.
     * For the given project, secret file extension
     * is read using the known extension length.
     */

    if (decode_extn(decInfo->fptr_stego, extn) == e_failure)
    {
        printf("Decode extn failed\n");
        fclose(decInfo->fptr_stego);
        return e_failure;
    }

    printf("INFO: Done\n");
    sleep(1);

    /* Create destination file */

    if (strcmp(decInfo->dest_fname, "output") == 0)
    {
        strcat(decInfo->dest_fname, extn);
    }

    decInfo->fptr_dest = fopen(decInfo->dest_fname, "wb");

    if (decInfo->fptr_dest == NULL)
    {
        printf("File open failed\n");
        fclose(decInfo->fptr_stego);
        return e_failure;
    }
    else
    {
        printf("INFO: Opened destination file\n");
    }

    sleep(1);

    /* Decode secret file size */

    printf("INFO: Decoding secret file size\n");
    sleep(1);

    int file_size;

    if (decode_secret_file_size(decInfo->fptr_stego,&file_size) == e_failure)
    {
        printf("Decode secret file size failed\n");

        fclose(decInfo->fptr_stego);
        fclose(decInfo->fptr_dest);

        return e_failure;
    }

    printf("INFO: Done\n");
    sleep(1);

    /* Decode secret file data */

    printf("INFO: Decoding secret file data\n");
    sleep(1);

    if (decode_secret_data(decInfo->fptr_stego,decInfo->fptr_dest,file_size) == e_failure)
    {
        printf("Decode secret data failed\n");

        fclose(decInfo->fptr_stego);
        fclose(decInfo->fptr_dest);

        return e_failure;
    }

    printf("INFO: Done\n");
    sleep(1);

    fclose(decInfo->fptr_stego);
    fclose(decInfo->fptr_dest);

    return e_success;
}


/* Skip BMP header */

Status skip_bmp_header(FILE *fptr_stego)
{
    if (fseek(fptr_stego, 54, SEEK_SET) != 0)
    {
        return e_failure;
    }

    return e_success;
}


/* Decode magic string */

Status decode_magic_string(FILE *fptr_stego,char *magic_string)
{
    unsigned char temp[8];

    for (int i = 0; i < strlen(MAGIC_STRING); i++)
    {
        if (fread(temp, 1, 8, fptr_stego) != 8)
        {
            return e_failure;
        }

        magic_string[i] = lsb_to_byte((char *)temp);
    }

    magic_string[strlen(MAGIC_STRING)] = '\0';

    return e_success;
}


/* Convert 8 LSB bits into one byte */

char lsb_to_byte(char *buffer)
{
    char data = 0;

    for (int i = 0; i < 8; i++)
    {
        char lsb = buffer[i] & 1;

        data = data | (lsb << (7 - i));
    }

    return data;
}


/* Convert 32 LSB bits into integer */

int lsb_to_size(char *buffer)
{
    int size = 0;

    for (int i = 0; i < 32; i++)
    {
        char lsb = buffer[i] & 1;

        size = size | (lsb << (31 - i));
    }

    return size;
}


/* Decode secret file extension */

Status decode_extn(FILE *fptr_stego, char *extn)
{
    char temp[8];

    /*
     * The current encoder stores the extension
     * ".txt" before the file size.
     *
     * MAX_FILE_SUFFIX is 5, so the extension can
     * contain up to 4 characters plus '\0'.
     *
     * For secret.txt, extension length is 4.
     */

    int extn_size = 4;

    for (int i = 0; i < extn_size; i++)
    {
        if (fread(temp, 1, 8, fptr_stego) != 8)
        {
            return e_failure;
        }

        extn[i] = lsb_to_byte(temp);
    }

    extn[extn_size] = '\0';

    return e_success;
}


/* Decode secret file size */

Status decode_secret_file_size(FILE *fptr_stego,int *file_size)
{
    char buffer[32];

    if (fread(buffer, 1, 32, fptr_stego) != 32)
    {
        return e_failure;
    }

    *file_size = lsb_to_size(buffer);

    return e_success;
}


/* Decode secret file data */

Status decode_secret_data(FILE *fptr_stego,FILE *fptr_dest,int file_size)
{
    char temp[8];

    for (int i = 0; i < file_size; i++)
    {
        if (fread(temp, 1, 8, fptr_stego) != 8)
        {
            return e_failure;
        }

        char ch = lsb_to_byte(temp);

        fputc(ch, fptr_dest);
    }

    return e_success;
}