#include <stdio.h>
#include "encode.h"
#include "decode.h"
#include "types.h"

int main(int argc, char *argv[])
{
    EncodeInfo encInfo;
    DecodeInfo decInfo;

    int ret = check_operation_type(argv);

    if (ret == e_unsupported)
    {
        printf("Error: Invalid operation\n");
        return 1;
    }

    if (ret == e_encode)
    {
        ret = read_and_validate_encode_args(argv, &encInfo);

        if (ret == e_failure)
        {
            printf("Invalid argument\n");
            return 1;
        }

        ret = do_encoding(&encInfo);

        if (ret == e_failure)
        {
            printf("Encoding failed\n");
            return 1;
        }

        printf("## Encoding done successfully ##\n");
    }

    if (ret == e_decode)
    {
        ret = read_and_validate_decode_args(argv, &decInfo);

        if (ret == e_failure)
        {
            printf("Invalid argument\n");
            return 1;
        }

        ret = do_decoding(&decInfo);

        if (ret == e_failure)
        {
            printf("Decoding failed\n");
            return 1;
        }

        printf("## Decoding done successfully ##\n");
    }

    return 0;
}