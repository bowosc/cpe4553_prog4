#include "blockdriver.h"
#include <stdio.h>
#include <unistd.h>
#include <fcntl.h>


int openDisk(char *filename, int nBytes) {
    /* 
    This functions opens a regular UNIX file and designates 
    the first nBytes of it as space for the emulated disk. 
    
    There 
    is no requirement to maintain integrity of any file 
    content beyond nBytes. 
    
    The return value is negative 
    on failure or a disk number on success. 
    */

    // as per directions
    if (nBytes == 0) {

        // If nBytes is 0, an existing disk is opened, and the 
        // content must not be overwritten in this function. 

        printf("An existing disk is opened, and the content must not be overwritten.\n");
        return -1; 
    } else if (nBytes < BLOCKSIZE) {

        // If nBytes 
        // is less than BLOCKSIZE failure should be returned. If 
        // nBytes > BLOCKSIZE and there is already a file by the 
        // given filename, that file’s content may be overwritten. 

        printf("nBytes < blocksize.\n");
        return -1;
    } else if (nBytes % BLOCKSIZE != 0) {

        // if nBytes is not exactly a multiple of BLOCKSIZE then 
        // the disk size will be the closest multiple of BLOCKSIZE 
        // that is lower than nByte (but greater than 0) 

        while (nBytes % BLOCKSIZE != 0) {

            nBytes--;

        }
    }


    int disk;
    disk = open(filename, O_RDWR | O_CREAT, 0644); // read/write, create if needed

    // make sure file opened correctly
    if (disk < 0) {
        printf("Error: Could not open file.\n");
        return -1;
    }

    // read/write/file operations go here

    // set file up to nBytes to all zeros
    char zero = 0;
    int i = 0;
    while (i < nBytes) {
        write(disk, &zero, 1); // set to zeros
        i++;
    }


    // return fptr
    return disk;

};

int closeDisk(int disk) {
    // close the file / disk
    if (close(disk) < 0) {
        return -1;
    }
    return 0;
}; 

int readBlock(int disk, int bNum, void *block) {
    /* 
    readBlock() reads an entire block of BLOCKSIZE bytes 
    from the open disk (identified by ‘disk’) and copies 
    the result into a local buffer (must be at least of 
    BLOCKSIZE bytes). The bNum is a logical block number, 
    which must be translated into a byte offset within the 
    disk. The translation from logical to physical block 
    is straightforward: bNum=0 is the very first byte of 
    the file. bNum=1 is BLOCKSIZE bytes into the disk, 
    bNum=n is n*BLOCKSIZE bytes into the disk. On success, 
    it returns 0. -1 or smaller is returned if disk is not 
    available (hasn’t been opened) or any other failures. 
    You must define your own error code system.
    */

    // disk must be a valid, open file descriptor
    if (disk < 0) {
        return -1;
    }

    // translate logical block number into a byte offset
    if (lseek(disk, bNum * BLOCKSIZE, SEEK_SET) < 0) {
        return -1;
    }

    // read one full block into the caller's buffer
    if (read(disk, block, BLOCKSIZE) != BLOCKSIZE) {
        return -1;
    }

    return 0;

};

int writeBlock(int disk, int bNum, void *block){
    /* 
    writeBlock() takes disk number ‘disk’ and logical block 
    number ‘bNum’ and writes the content of the buffer ‘block’ 
    to that location. ‘block’ must be a buffer of BLOCKSIZE bytes 
    long. Just as in readBlock(), writeBlock() must translate 
    the logical block bNum to the correct byte position in the 
    file. On success, it returns 0. -1 or smaller is returned 
    if disk is not available (i.e. hasn’t been opened) or any 
    other failures. You must define your own error code system. 
    */


    // Foaad sez: everything should actually write to disk. don't just keep it in
    // memory. try running program twice to check.

    // disk must be a valid & open file pointer
    if (disk < 0) {
        return -1;
    }

    // translate logical block number into a byte offset
    int seekretval = lseek(disk, bNum * BLOCKSIZE, SEEK_SET);

    if (seekretval < 0) {
        printf("lseek hit an error");
        return -1;
    }

    // write one full block straight to disk (no stdio buffering)
    int retval = write(disk, block, BLOCKSIZE);
    
    
    if (retval != BLOCKSIZE) {

        printf("write returned a value different from BLOCKSIZE!");
        return -1; 

    } else {
        return 0;
    }

};
