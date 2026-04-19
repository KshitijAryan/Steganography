#include <stdio.h>
#include <string.h>

#include "decode.h"
#include "encode.h"
#include "types.h"

// check operation type from command line
OperationType check_operation_type(char* argv[])
{
    if (strcmp(argv[1], "-e") == 0)
    {
        // encoded selected
        return e_encode;
    }
    else if (strcmp(argv[1], "-d") == 0)
    {
        // decode selected
        return e_decode;
    }
    else
    {
        // unsupported option
        return e_unsupported;
    }
}
int main(int argc, char* argv[])
{
    EncodeInfo encInfo;
    // check for minium arguments
    if (argc < 2)
    {
        printf("Usage: %s -e/-d <other_args>\n", argv[0]);
        return 1;
    }

    // determine operation
    OperationType res = check_operation_type(argv);

    if (res == e_encode)
    {
        // encode into struct
        EncodeInfo encInfo;

        // validate encode arguments
        if (read_and_validate_encode_args(argc, argv, &encInfo) == e_success)
        {
            printf("Arguments  passed successfully\n");

            // perform encoding
            if (do_encoding(&encInfo) == e_success)
            {
                printf("Encoding completed successfully\n");
            }
            else
            {
                printf("Encoding failed\n");
            }
        }
        else
        {
            printf("failed to pass the arguments\n");
        }
    }
    else if (res == e_decode)
    {
        // decode info struct
        decodeInfo decInfo;

        // validate decode arguments
        if (read_and_validate_decode_args(argc, argv, &decInfo) == e_success)
        {
            printf("Decode arguments validated successfully\n");

            // perform decode arguments
            if (do_decoding(&decInfo) == e_success)
            {
                printf("Decoding completed successfully\n");
            }
            else
            {
                printf("decoding failed\n");
            }
        }
        else
        {
            printf("failed to validate decode carguments\n");
        }
    }

    return 0;
}
