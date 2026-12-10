#ifndef TINYFS_ERRNO_H
#define TINYFS_ERRNO_H


// idk if we need to use all of these, these are from a list i found online
// See 'man 3 errno' on unix server 

// Generic success
#define TFS_SUCCESS 0

// libDisk errors
#define TFS_EDISKOPEN -1 // could not open the underlying Unix file
#define TFS_EDISKSIZE -2 // requested disk size is smaller than BLOCKSIZE
#define TFS_EBADDISK -3 // disk number is invalid / not opened
#define TFS_EBADBLOCK -4 // logical block number out of range
#define TFS_EIO -5 // read()/write()/lseek() failed on the disk file

// file system errors
#define TFS_ENOTMOUNTED -6  // no file system is currently mounted
#define TFS_EMOUNTED -7  // a file system is already mounted
#define TFS_EBADMAGIC -8  // magic number mismatch; not a TinyFS disk
#define TFS_EBADFD -9  // file descriptor not in the resource table
#define TFS_ENOSPACE -10  // no free blocks available on the disk
#define TFS_ENOFILE -11 // named file does not exist
#define TFS_EEXISTS -12 // file already exists
#define TFS_ENAMELEN -13 // file name too long or otherwise invalid
#define TFS_EEOF -14  // file pointer is at/past end of file
#define TFS_EBADSEEK -15 // seek offset out of range
#define TFS_ERONLY -16 // operation not permitted on a read-only file
#define TFS_ECORRUPT -17 // file system failed a consistency check

// encryption errors
#define TFS_ECRYPTO -18 // failed to encrypt
#define TFS_EBADPASS -19 // wrong password to decrypt disk

#endif
