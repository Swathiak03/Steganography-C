#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "encode.h"
#include "types.h"
#include "common.h"
/* Function Definitions */
/* Check operation type */
OperationType check_operation_type(char *argv[])
{
    if (argv[1] == NULL)
        return e_unsupported;

    if (strcmp(argv[1], "-e") == 0)
        return e_encode;

    if (strcmp(argv[1], "-d") == 0)
        return e_decode;

    return e_unsupported;
}

/* Read and validate Encode arguments */
Status read_and_validate_encode_args(char *argv[], EncodeInfo *encInfo)
{
    char *dot;

    if (argv[2] == NULL)
    {
        printf("Source image file not passed\n");
        return e_failure;
    }

    if (strstr(argv[2], ".bmp") == NULL)
    {
        printf("Invalid source image file\n");
        return e_failure;
    }

    if (argv[3] == NULL)
    {
        printf("Secret file not passed\n");
        return e_failure;
    }

    encInfo->src_image_fname = argv[2];
    encInfo->secret_fname = argv[3];

    if (argv[4] == NULL)
    {
        encInfo->stego_image_fname = "stego.bmp";
    }
    else
    {
        encInfo->stego_image_fname = argv[4];
    }

    /* Get secret file extension */
    dot = strrchr(encInfo->secret_fname, '.');

    if (dot == NULL)
    {
        printf("Secret file extension not found\n");
        return e_failure;
    }

    strcpy(encInfo->extn_secret_file, dot);

    return e_success;
}

/* Get image size
 * Input: Image file ptr
 * Output: width * height * bytes per pixel (3 in our case)
 * Description: In BMP Image, width is stored in offset 18,
 * and height after that. size is 4 bytes
 */
uint get_image_size_for_bmp(FILE *fptr_image)
{
    uint width, height;
    // Seek to 18th byte
    fseek(fptr_image, 18, SEEK_SET);

    // Read the width (an int)
    fread(&width, sizeof(int), 1, fptr_image);
    printf("width = %u\n", width);

    // Read the height (an int)
    fread(&height, sizeof(int), 1, fptr_image);
    printf("height = %u\n", height);

    // Return image capacity
    return width * height * 3;
}
/* Get file size */ 
uint get_file_size(FILE *fptr) 
{ 
    uint size; 
    fseek(fptr, 0, SEEK_END); 
    size = ftell(fptr); 
    rewind(fptr); 
    return size; 
}

/* 
 * Get File pointers for i/p and o/p files
 * Inputs: Src Image file, Secret file and
 * Stego Image file
 * Output: FILE pointer for above files
 * Return Value: e_success or e_failure, on file errors
 */
Status open_files(EncodeInfo *encInfo)
{
    // Src Image file
    encInfo->fptr_src_image = fopen(encInfo->src_image_fname, "rb");
    // Do Error handling
    if (encInfo->fptr_src_image == NULL)
    {
    	perror("fopen");
    	fprintf(stderr, "ERROR: Unable to open file %s\n", encInfo->src_image_fname);

    	return e_failure;
    }

    // Secret file
    encInfo->fptr_secret = fopen(encInfo->secret_fname, "rb");
    // Do Error handling
    if (encInfo->fptr_secret == NULL)
    {
    	perror("fopen");
    	fprintf(stderr, "ERROR: Unable to open file %s\n", encInfo->secret_fname);
        fclose(encInfo->fptr_src_image);
    	return e_failure;
    }

    // Stego Image file
    encInfo->fptr_stego_image = fopen(encInfo->stego_image_fname, "wb");
    // Do Error handling
    if (encInfo->fptr_stego_image == NULL)
    {
    	perror("fopen");
    	fprintf(stderr, "ERROR: Unable to open file %s\n", encInfo->stego_image_fname);
        fclose(encInfo->fptr_src_image); 
        fclose(encInfo->fptr_secret);
    	return e_failure;
    }

    // No failure return e_success
    return e_success;
}
/* Check capacity */ 
Status check_capacity(EncodeInfo *encInfo) 
{ 
    uint image_capacity; 
    uint required_capacity; 
    image_capacity = get_image_size_for_bmp(encInfo->fptr_src_image); 
    encInfo->image_capacity = image_capacity; 
    encInfo->size_secret_file = get_file_size(encInfo->fptr_secret); 
    required_capacity = (strlen(MAGIC_STRING) + strlen(encInfo->extn_secret_file) + sizeof(int) + encInfo->size_secret_file) * 8; 
    if (image_capacity >= required_capacity) 
    { 
        return e_success; 
    } 
    return e_failure; 
}
/* Copy BMP header */ 
Status copy_bmp_header(FILE *fptr_src_image, FILE *fptr_dest_image) 
{ 
    char header[54]; 
    rewind(fptr_src_image); 
    if (fread(header, 1, 54, fptr_src_image) != 54) 
    { 
        return e_failure; 
    } 
    if (fwrite(header, 1, 54, fptr_dest_image) != 54) 
    { 
        return e_failure; 
    } 
    return e_success; 
}
/* Encode one byte into LSB */ 
Status encode_byte_to_lsb(char data, char *image_buffer[8]) 
{ 
    int i; 
    for (i = 0; i < 8; i++) 
    { 
        image_buffer[i][0] = (image_buffer[i][0] & 0xFE) | ((data >> (7 - i)) & 1); 
    } 
    return e_success; 
}
/* Encode size into LSB */ 
Status encode_size_to_lsb(int data, int *image_buffer) 
{ 
    int i; 
    for (i = 0; i < 32; i++) 
    { 
        image_buffer[i] = (image_buffer[i] & ~1) | ((data >> (31 - i)) & 1); 
    } 
    return e_success; 
}
/* Encode data into image */ 
Status encode_data_to_image(char *data, int size, FILE *fptr_src_image, FILE *fptr_stego_image) 
{ 
    char image_buffer[8]; 
    char *buffer[8]; 
    int i, j; 
    for (i = 0; i < size; i++) 
    { 
        /* Read 8 bytes from source image */ 
        if (fread(image_buffer, 1, 8, fptr_src_image) != 8) 
        { 
            return e_failure; 
        } 
        /* Store address of each byte */ 
        for (j = 0; j < 8; j++) 
        { 
            buffer[j] = &image_buffer[j]; 
        } 
        /* Encode one character */ 
        if (encode_byte_to_lsb(data[i], buffer) == e_failure) 
        { 
            return e_failure; 
        } 
        /* Write modified bytes */ 
        if (fwrite(image_buffer, 1, 8, fptr_stego_image) != 8) 
        { 
            return e_failure; 
        } 
    } 
    return e_success; 
}
/* Encode magic string */ 
Status encode_magic_string(const char *magic_string, EncodeInfo *encInfo) 
{ 
    return encode_data_to_image( (char *)magic_string, strlen(magic_string), encInfo->fptr_src_image, encInfo->fptr_stego_image); 
} 
/* Encode secret file extension */ 
Status encode_secret_file_extn(const char *file_extn, EncodeInfo *encInfo) 
{ 
    return encode_data_to_image( (char *)file_extn, strlen(file_extn), encInfo->fptr_src_image, encInfo->fptr_stego_image); 
}
/* Encode secret file size */ 
Status encode_secret_file_size(long file_size, EncodeInfo *encInfo) 
{ 
    char image_buffer[32]; 
    int i; 
    /* Read 32 bytes from source image */ 
    if (fread(image_buffer, 1, 32, encInfo->fptr_src_image) != 32) 
    { 
        return e_failure; 
    } 
    /* Encode 32-bit file size */ 
    for (i = 0; i < 32; i++) 
    { 
        image_buffer[i] = (image_buffer[i] & 0xFE) | ((file_size >> (31 - i)) & 1); 
    } 
    /* Write modified bytes */ 
    if (fwrite(image_buffer, 1, 32, encInfo->fptr_stego_image) != 32) 
    { 
        return e_failure; 
    } 
    return e_success; 
} 
/* Encode secret file data */ 
Status encode_secret_file_data(EncodeInfo *encInfo) 
{ 
    char data; 
    rewind(encInfo->fptr_secret); 
    while (fread(&data, 1, 1, encInfo->fptr_secret) == 1) 
    { 
        if (encode_data_to_image( &data, 1, encInfo->fptr_src_image, encInfo->fptr_stego_image) == e_failure) 
        { 
            return e_failure; 
        } 
    } 
    return e_success; 
} 
/* Copy remaining image data */ 
Status copy_remaining_img_data(FILE *fptr_src, FILE *fptr_dest) 
{ 
    char buffer[1024]; 
    size_t bytes; 
    while ((bytes = fread(buffer, 1, 1024, fptr_src)) > 0) 
    { 
        if (fwrite(buffer, 1, bytes, fptr_dest) != bytes) 
        { 
            return e_failure; 
        } 
    } 
    return e_success; 
} 
/* Perform encoding */ 
Status do_encoding(EncodeInfo *encInfo) 
{ 
    /* Open files */ 
    if (open_files(encInfo) == e_failure) 
    { 
        return e_failure; 
    } 
    /* Check capacity */ 
    if (check_capacity(encInfo) == e_failure) 
    { 
        printf("ERROR: Insufficient image capacity\n"); 
        return e_failure; 
    } 
    /* Copy BMP header */ 
    if (copy_bmp_header( encInfo->fptr_src_image, encInfo->fptr_stego_image) == e_failure) 
    { 
        return e_failure; 
    } 
    /* Encode magic string */ 
    if (encode_magic_string( MAGIC_STRING, encInfo) == e_failure) 
    { 
        return e_failure; 
    } 
    /* Encode secret file extension */ 
    if (encode_secret_file_extn( encInfo->extn_secret_file, encInfo) == e_failure) 
    { 
        return e_failure; 
    } 
    /* Encode secret file size */ 
    if (encode_secret_file_size( encInfo->size_secret_file, encInfo) == e_failure) 
    { 
        return e_failure; 
    } 
    /* Encode secret file data */ 
    if (encode_secret_file_data(encInfo) == e_failure) 
    { 
        return e_failure; 
    } 
    /* Copy remaining image data */ 
    if (copy_remaining_img_data( encInfo->fptr_src_image, encInfo->fptr_stego_image) == e_failure) 
    { 
        return e_failure; 
    } 
    /* Close files */ 
    fclose(encInfo->fptr_src_image); 
    fclose(encInfo->fptr_secret); 
    fclose(encInfo->fptr_stego_image); 
    return e_success; 
}