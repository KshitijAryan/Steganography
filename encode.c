#include "encode.h"

#include <stdio.h>
#include <string.h>

#include "common.h"
#include "types.h"

/* Function Definitions */
uint get_image_size_for_bmp(FILE* fptr_image)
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

Status open_files(EncodeInfo* encInfo)
{
    // Src Image file
    encInfo->fptr_src_image = fopen(encInfo->src_image_fname, "rb");
    // Do Error handling
    if (encInfo->fptr_src_image == NULL)
    {
        perror("fopen");
        fprintf(stderr, "ERROR: Unable to open file %s\n",
                encInfo->src_image_fname);

        return e_failure;
    }

    // Secret file
    encInfo->fptr_secret = fopen(encInfo->secret_fname, "r");
    // Do Error handling
    if (encInfo->fptr_secret == NULL)
    {
        perror("fopen");
        fprintf(stderr, "ERROR: Unable to open file %s\n",
                encInfo->secret_fname);

        return e_failure;
    }

    // Stego Image file
    encInfo->fptr_stego_image = fopen(encInfo->stego_image_fname, "wb");
    // Do Error handling
    if (encInfo->fptr_stego_image == NULL)
    {
        perror("fopen");
        fprintf(stderr, "ERROR: Unable to open file %s\n",
                encInfo->stego_image_fname);

        return e_failure;
    }

    // No failure return e_success
    return e_success;
}

Status read_and_validate_encode_args(int argc, char* argv[],
                                     EncodeInfo* encInfo)
{
    // check for valid number of arguments
    if (argc != 4 && argc != 5)
    {
        return e_failure;
    }
    // checking source image file is a bmp file
    else if (strstr(argv[2], ".bmp") == NULL)
    {
        return e_failure;
    }
    // checking for secret file is supported or not
    else if (strstr(argv[3], ".txt") == NULL && strstr(argv[3], ".c") == NULL &&
             strstr(argv[3], ".sh") == NULL)
    {
        return e_failure;
    }
    else
    {
        // storing source image and secret file name
        encInfo->src_image_fname = argv[2];
        encInfo->secret_fname = argv[3];

        // taking and storing secret file extension
        strcpy(encInfo->extn_secret_file, strchr(argv[3], '.'));

        if (argc == 5)
        {
            encInfo->stego_image_fname = argv[4];
        }
        else
        {
            encInfo->stego_image_fname = "stego.bmp";
        }

        return e_success;
    }
}

uint get_file_size(FILE* fptr)
{
    uint size;

    fseek(fptr, 0, SEEK_END);  // move file pointer to end
    size = ftell(fptr);        // get current position
    rewind(fptr);              // bring pointer back to beginning

    return size;
}

Status check_capacity(EncodeInfo* encInfo)
{
    // total capicity of the source BMP image
    encInfo->image_capacity = get_image_size_for_bmp(encInfo->fptr_src_image);

    // for size of the secret file in bytes
    encInfo->size_secret_file = get_file_size(encInfo->fptr_secret);

    // variable to store total rquired capacity in bits
    uint required_capacity;

    // calculate required capacity
    required_capacity = (strlen(MAGIC_STRING) * 8) + (sizeof(int) * 8) +
                        (strlen(encInfo->extn_secret_file) * 8) +
                        (sizeof(int) * 8) + (encInfo->size_secret_file * 8);

    // check image capacity
    if (encInfo->image_capacity >= required_capacity)
    {
        return e_success;
    }
    else
    {
        return e_failure;
    }
}

Status copy_bmp_header(FILE* fptr_src_image, FILE* fptr_dest_image)
{
    // buffer for 54 bytes BMP header
    char buffer[54];

    // move to start
    rewind(fptr_src_image);

    // read BMP header
    if (fread(buffer, 54, 1, fptr_src_image) != 1)
    {
        printf("Failed reading\n");
        return e_failure;
    }

    // write BMP header
    if (fwrite(buffer, 54, 1, fptr_dest_image) != 1)
    {
        printf("Failed reading");
        return e_failure;
    }

    // Header copied
    printf("copied successfully\n");
    return e_success;
}

Status encode_byte_to_lsb(char data, char* image_buffer)
{
    int i;

    // loop through 8 bits
    for (i = 0; i < 8; i++)
    {
        // clear LSB and store one bit of data
        image_buffer[i] = (image_buffer[i] & 0xFE) | (data >> (7 - i) & 1);
    }

    return e_success;
}

Status encode_data_to_image(const char* data, int size, FILE* fptr_src_image,
                            FILE* fptr_stego_image)
{
    char buffer[8];
    int i;

    // encode each byte of data
    for (i = 0; i < size; i++)
    {
        // read 8 bytes from source image
        if (fread(buffer, 1, 8, fptr_src_image) != 8)
        {
            printf("Error reading from source image\n");
            return e_failure;
        }

        // encode one byte into image buffer
        encode_byte_to_lsb(data[i], buffer);

        // write encoded bytes to stego imaage
        if (fwrite(buffer, 1, 8, fptr_stego_image) != 8)
        {
            printf("Error writing to stego image\n");
            return e_failure;
        }
    }
    return e_success;
}

Status encode_magic_string(const char* magic_string, EncodeInfo* encInfo)
{
    // encode magic string into image
    if (encode_data_to_image(magic_string, strlen(magic_string),
                             encInfo->fptr_src_image,
                             encInfo->fptr_stego_image) == e_success)
    {
        printf("Magic string encoded into image successfully\n");
        return e_success;
    }
    else
    {
        printf("Failed to encode magic string\n");
        return e_failure;
    }
}

Status encode_size_to_lsb(int data, char* image_buffer)
{
    int i;

    // loop for 32 bits
    for (i = 0; i < 32; i++)
    {
        // get one bit from data
        char bit = (data >> (31 - i) & 0x01);

        // clear LSB
        image_buffer[i] = image_buffer[i] & 0xFE;

        // set LSB with data bit
        image_buffer[i] = image_buffer[i] | bit;
    }

    return e_success;
}

Status encode_secret_file_extn_size(long file_size, EncodeInfo* encInfo)
{
    {
        char buffer[32];

        // read 32 bytes from source image
        if (fread(buffer, 1, 32, encInfo->fptr_src_image) != 32)
        {
            printf("Failed to read\n");
            return e_failure;
        }
        // encode file size into LSB
        if (encode_size_to_lsb(file_size, buffer) != e_success)
        {
            printf("failed to encode\n");
            return e_failure;
        }
        // write modified bytes to stego image
        if (fwrite(buffer, 1, 32, encInfo->fptr_stego_image) != 32)
        {
            printf("failed to write\n");
            return e_failure;
        }
    }
    return e_success;
}

Status encode_secret_file_extn(const char* file_extn, EncodeInfo* encInfo)
{
    // encode file extension into image
    if (encode_data_to_image(file_extn, strlen(file_extn),
                             encInfo->fptr_src_image,
                             encInfo->fptr_stego_image) == e_success)
    {
        return e_success;
    }

    else
    {
        printf("Failed to encode\n");
        return e_failure;
    }
}

Status encode_secret_file_size(long file_size, EncodeInfo* encInfo)
{
    char buffer[32];
    // read 32 bytes from source image
    if (fread(buffer, 1, 32, encInfo->fptr_src_image) != 32)
    {
        printf("Failed to read image\n");
        return e_failure;
    }
    // encode file into LSB
    if (encode_size_to_lsb(file_size, buffer) != e_success)
    {
        printf("Failed to encode\n");
        return e_failure;
    }
    // write encoded data to stego image
    if (fwrite(buffer, 1, 32, encInfo->fptr_stego_image) != 32)
    {
        printf("failed to write\n");
        return e_failure;
    }
    return e_success;
}

Status encode_secret_file_data(EncodeInfo* encInfo)
{
    char buffer[encInfo->size_secret_file];

    // Read secret file data
    if (fread(buffer, 1, encInfo->size_secret_file, encInfo->fptr_secret) !=
        encInfo->size_secret_file)
    {
        printf("Failed to read\n");
        return e_failure;
    }

    // encode secret data into image
    if (encode_data_to_image(buffer, encInfo->size_secret_file,
                             encInfo->fptr_src_image,
                             encInfo->fptr_stego_image) != e_success)
    {
        printf("Failed to encode\n");
        return e_failure;
    }

    return e_success;
}

Status copy_remaining_img_data(FILE* fptr_src, FILE* fptr_dest)
{
    char buffer;

    // copy remaining bytes
    while (fread(&buffer, 1, 1, fptr_src) == 1)
    {
        // write to destination image
        if (fwrite(&buffer, 1, 1, fptr_dest) != 1)
        {
            printf("Failed to write remaining data\n");
            return e_failure;
        }
    }
    return e_success;
}

Status do_encoding(EncodeInfo* encInfo)
{
    // open all required files
    if (open_files(encInfo) == e_success)
    {
        printf("File open successfully\n");
    }
    else
    {
        printf("Failed to open file\n");
        return e_failure;
    }
    // check image capacity
    if (check_capacity(encInfo) == e_success)
    {
        printf("Image has sufficient cpacity\n");
    }
    else
    {
        printf("Insufficient image cpacity\n");
        return e_failure;
    }
    // copy BMP header
    if (copy_bmp_header(encInfo->fptr_src_image, encInfo->fptr_stego_image) ==
        e_success)
    {
        printf("BMP header copied successfully\n");
    }
    else
    {
        printf("Failed to copy BMP header\n");
        return e_failure;
    }
    // encode magic string
    if (encode_magic_string(MAGIC_STRING, encInfo) == e_success)
    {
        printf("Magic string encoded successfully\n");
    }
    else
    {
        printf("Failed to encode magic string\n");
        return e_failure;
    }
    // encode secret file extension size
    if (encode_secret_file_extn_size(strlen(encInfo->extn_secret_file),
                                     encInfo) == e_success)
    {
        printf("Secret file extension size encoded successfully\n");
    }
    else
    {
        printf("Failed to encode\n");
        return e_failure;
    }
    // encode secret file extension
    if (encode_secret_file_extn(encInfo->extn_secret_file, encInfo) ==
        e_success)
    {
        printf("secret file extension encoded successfully\n");
    }
    else
    {
        printf("Failed ti encode\n");
        return e_failure;
    }
    // encode secret file size
    if (encode_secret_file_size(encInfo->size_secret_file, encInfo) ==
        e_success)
    {
        printf("Secret file size encoded successfully\n");
    }
    else
    {
        printf("failed to encode size\n");
        return e_failure;
    }
    // encoede secret file data
    if (encode_secret_file_data(encInfo) == e_success)
    {
        printf("Secret file data encoded successfully\n");
    }
    else
    {
        printf("Failed to encode secret file\n");
        return e_failure;
    }
    // copy remaining image data
    if (copy_remaining_img_data(encInfo->fptr_src_image,
                                encInfo->fptr_stego_image) == e_success)
    {
        printf("remaining image data copied successfully\n");
    }
    else
    {
        printf("failed to copy remaining image data\n");
        return e_failure;
    }
    return e_success;
}
