#include <stdio.h>
#include<string.h>
#include "encode.h"
#include "decode.h"
#include "types.h"

OperationType check_operation_type(char *argv[])
{
    if(strcmp(argv[1],"-e")==0)
        return e_encode;
    else if(strcmp(argv[1],"-d")==0)
        return e_decode;
    else
        return e_unsupported;


}

int main(int argc , char *argv[])
{
    if(argc < 2)
    {
        printf("ERROR: Insufficient arguments\n");
        return 1;
    }
    OperationType res = check_operation_type(argv);

    if(res == e_encode)
    {

        // do_encode
        EncodeInfo encInfo;
        if(read_and_validate_encode_args(argv, &encInfo) == e_success)
        {
             printf("Encoding is selected and validated\n");
            if(do_encoding(&encInfo) == e_success)
            {
                printf("Encoding is completed successfully\n");
            }
            else
            {
                printf("Encoding is failed\n");
                return 1;
            }
        }
        else
        {
            printf("Encoding validation is a failure\n");
            return 1;
        }
    }
    else if(res == e_decode)
    {
        //do_decode
        DecodeInfo decInfo;

        if(read_and_validate_decode_args(argv, &decInfo) == e_success)
        {
            printf("Decoding is selected and validated\n");

            if(do_decoding(&decInfo) == e_success)
            {
                printf("Decoding is completed successfully\n");
            }
            else
            {
                printf("Decoding is failed\n");
                return 1;
            }
        }
        else
        {
            printf("Decoding validation is a failure\n");
            return 1;
        }
    }
    else
    {
        // Print error
        // exit;
          printf("ERROR: Unsupported operation\n");
        return 1;
    }

    return 0;
    
}
