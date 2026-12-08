#include "blockdriver.h"
#include "tinyFS.h"
#include "tinyFS_errno.h"
#include <stdio.h>
#include <string.h>
#include <time.h>

// Block type codes (byte 0 of each block)
enum BlockModes {
  BLOCK_SUPER = 1,
  BLOCK_INODE = 2,
  BLOCK_EXTENT = 3,
  BLOCK_FREE = 4,
};

// Magic number (byte 1 of each block)
#define TFS_MAGIC 0x44

// Byte offsets shared by all blocks
enum BlockOffsets {
  OFF_TYPE = 0,
  OFF_MAGIC = 1,
  OFF_LINK = 2, // next-block pointer: free chain, extent chain, or inode's
                // first extent
  OFF_DATA = 4, // where block content starts

  // Superblock-only
  OFF_NBLOCKS = 4, // int: total number of blocks on the disk

  // Inode-only
  OFF_NAME = 4,  // file name (up to 10 chars + null)
  OFF_SIZE = 16, // int, file size in bytes

  // Timestamp stuff
  OFF_CREATED_TIME = 20,  // int, creation time
  OFF_MODIFIED_TIME = 24, // int, last-modified
  OFF_ACCESS_TIME = 28,   // int, last-access
  // RDONLY-RW stuff
  OFF_RW_MODE = 32,
};

#define DATA_PER_BLOCK (BLOCKSIZE - OFF_DATA)

#define MAX_OPEN 20

// in-memory state for the one mounted file system
static int mountedDisk = -1;
static int numBlocks = 0;

typedef struct openFileEntry {
  int inUse;
  int inode; // inode block number
  int ptr;   // file pointer (byte offset into the file content)
} openFileEntry;

static openFileEntry openTable[MAX_OPEN];

// removes the first block from the free list and returns its number.
// if disk is full, returns a negative error code
static int allocBlock(void) {
  unsigned char super[BLOCKSIZE];
  unsigned char blk[BLOCKSIZE];

  if (readBlock(mountedDisk, 0, super) < 0)
    return TFS_EIO;
  int first = super[OFF_LINK];

  // no free blocks
  if (first == 0)
    return TFS_ENOSPACE;

  if (readBlock(mountedDisk, first, blk) < 0)
    return TFS_EIO;
  super[OFF_LINK] = blk[OFF_LINK]; // advance the free-list head
  if (writeBlock(mountedDisk, 0, super) < 0)
    return TFS_EIO;

  return first;
}

// marks block bNum free and pushes it onto the front of the free list.
static int freeBlock(int bNum) {
  unsigned char super[BLOCKSIZE];
  unsigned char blk[BLOCKSIZE];

  if (readBlock(mountedDisk, 0, super) < 0)
    return TFS_EIO;

  memset(blk, 0, BLOCKSIZE);
  blk[OFF_TYPE] = BLOCK_FREE;
  blk[OFF_MAGIC] = TFS_MAGIC;
  blk[OFF_LINK] = super[OFF_LINK]; // old head becomes our next
  if (writeBlock(mountedDisk, bNum, blk) < 0)
    return TFS_EIO;

  super[OFF_LINK] = bNum; // new head is this block
  if (writeBlock(mountedDisk, 0, super) < 0)
    return TFS_EIO;

  return TFS_SUCCESS;
}

/*
Makes a blank TinyFS file system of size nBytes on the unix file
specified by 'filename'. Opens the file via libDisk, initializes all
data to 0x00, sets magic numbers, and initializes/writes the superblock
and free blocks. Returns a success/error code.
*/
int tfs_mkfs(char *filename, int size_bytes) {
  int disk = openDisk(filename, size_bytes);
  if (disk < 0) {
    return TFS_EDISKOPEN;
  }

  int total = size_bytes / BLOCKSIZE;

  // requested disk size is smaller than BLOCKSIZE so we couldn't even fit a
  // block into it
  if (total < 2) {
    closeDisk(disk);
    return TFS_EDISKSIZE;
  }

  unsigned char tmp_block[BLOCKSIZE];

  memset(tmp_block, 0, BLOCKSIZE); // 0-init the block
  tmp_block[OFF_TYPE] = BLOCK_FREE;
  tmp_block[OFF_MAGIC] = TFS_MAGIC;

  // Blocks 1 to total-1 are free and chained together; 0 is the end
  for (int i = 1; i < total; i++) {
    tmp_block[OFF_LINK] = (i + 1 < total) ? (i + 1) : 0;

    if (writeBlock(disk, i, tmp_block) < 0) {
      closeDisk(disk);
      return TFS_EIO;
    }
  }

  // Superblock at block 0: magic, first free block, and the block count
  memset(tmp_block, 0, BLOCKSIZE); // 0-init
  tmp_block[OFF_TYPE] = BLOCK_SUPER;
  tmp_block[OFF_MAGIC] = TFS_MAGIC;
  tmp_block[OFF_LINK] = 1; // first free block
  memcpy(tmp_block + OFF_NBLOCKS, &total, sizeof(int));

  if (writeBlock(disk, 0, tmp_block) < 0) {
    closeDisk(disk);
    return TFS_EIO;
  }

  closeDisk(disk);
  return TFS_SUCCESS;
}

/*
Mounts the TinyFS file system located within 'diskname'. Verifies the
file system is the correct type (magic number). Only one file system
may be mounted at a time. Returns a success/error code.
*/
int tfs_mount(char *diskname) {

  // no file system mounted
  if (mountedDisk != -1)
    return TFS_EMOUNTED;

  int disk = openDisk(diskname, 0); // open existing disk without erasing it

  // could not open the underlying Unix file
  if (disk < 0)
    return TFS_EDISKOPEN;

  unsigned char super[BLOCKSIZE];
  if (readBlock(disk, 0, super) < 0) {
    closeDisk(disk);
    return TFS_EIO;
  }
  if (super[OFF_TYPE] != BLOCK_SUPER || super[OFF_MAGIC] != TFS_MAGIC) {
    closeDisk(disk);

    // bad magic. magic number doesn't match the magic number we set
    return TFS_EBADMAGIC;
  }

  mountedDisk = disk;
  memcpy(&numBlocks, super + OFF_NBLOCKS, sizeof(int));
  for (int i = 0; i < MAX_OPEN; i++)
    openTable[i].inUse = 0;

  return TFS_SUCCESS;
}

/*
Cleanly unmounts the currently mounted file system. Returns a
success/error code.
*/
int tfs_unmount(void) {
  // wasn't mounted
  if (mountedDisk == -1)
    return TFS_ENOTMOUNTED;

  closeDisk(mountedDisk);
  mountedDisk = -1;
  numBlocks = 0;

  return TFS_SUCCESS;
}

/*
Creates or opens a file for reading and writing on the currently
mounted file system. Creates a dynamic resource table entry and returns
a file descriptor referencing that entry.
*/
fileDescriptor tfs_openFile(char *name) {

  // wasn't mounted
  if (mountedDisk == -1)
    return TFS_ENOTMOUNTED;

  // file name too long
  if (strlen(name) > 10)
    return TFS_ENAMELEN;

  unsigned char blk[BLOCKSIZE];
  int inode = -1;

  // look for an existing inode with this name
  for (int i = 1; i < numBlocks; i++) {
    if (readBlock(mountedDisk, i, blk) < 0)
      return TFS_EIO;

    // big if statement
    if (blk[OFF_TYPE] == BLOCK_INODE &&
        strcmp((char *)(blk + OFF_NAME), name) == 0) {

      // set access time to now
      int now = (int)time(NULL);
      memcpy(blk + OFF_ACCESS_TIME, &now, sizeof(int));
      writeBlock(mountedDisk, i, blk);

      inode = i;
      break;
    }
  }

  // Not found: allocate a block and write a new inode
  if (inode == -1) {
    inode = allocBlock();
    if (inode < 0)
      return inode;

    memset(blk, 0, BLOCKSIZE);
    blk[OFF_TYPE] = BLOCK_INODE; // set block as an inode
    blk[OFF_MAGIC] = TFS_MAGIC;  // set magic number
    blk[OFF_LINK] = 0;           // no data extents yet

    // set timestamps all to now
    int now = (int)time(NULL);
    memcpy(blk + OFF_CREATED_TIME, &now, sizeof(int));
    memcpy(blk + OFF_ACCESS_TIME, &now, sizeof(int));
    memcpy(blk + OFF_MODIFIED_TIME, &now, sizeof(int));

    strcpy((char *)(blk + OFF_NAME),
           name); // copy file name into block, starting at block start + name
                  // offset
    int zero = 0;
    memcpy(blk + OFF_SIZE, &zero, sizeof(int));

    if (writeBlock(mountedDisk, inode, blk) < 0)
      return TFS_EIO;
  }

  // give back the first free slot in the resource table
  for (int fd = 0; fd < MAX_OPEN; fd++) {
    if (!openTable[fd].inUse) {
      openTable[fd].inUse = 1;
      openTable[fd].inode = inode;
      openTable[fd].ptr = 0;
      return fd;
    }
  }
  return TFS_EBADFD; // table full
}

/*
Closes the file, de-allocates all system resources, and removes the
resource table entry.
*/
int tfs_closeFile(fileDescriptor FD) {
  if (FD < 0 || FD >= MAX_OPEN || !openTable[FD].inUse)
    return TFS_EBADFD;

  openTable[FD].inUse = 0;
  return TFS_SUCCESS;
}

int tfs_readFileInfo(fileDescriptor FD) {

  // just returns created time. see below functions

  /*
  Timestamps (10%)
  implement creation, modification and access timestamps for each file to be
  stored in the inode block

  returns the file’s creation time or all info (up to you if you want to make
  multiple functions)

  return format is up to you
  */

  if (mountedDisk == -1)
    return TFS_ENOTMOUNTED; // not mounted
  if (FD < 0 || FD >= MAX_OPEN || !openTable[FD].inUse)
    return TFS_EBADFD; // bad fd

  unsigned char iblk[BLOCKSIZE];
  if (readBlock(mountedDisk, openTable[FD].inode, iblk) < 0)
    return TFS_EIO;

  // return the file's creation time
  int created;
  memcpy(&created, iblk + OFF_CREATED_TIME, sizeof(int));
  return created;
}

int tfs_getFileModifiedTime(fileDescriptor FD) {

  // same as above but for modified time

  if (mountedDisk == -1)
    return TFS_ENOTMOUNTED; // not mounted
  if (FD < 0 || FD >= MAX_OPEN || !openTable[FD].inUse)
    return TFS_EBADFD; // bad fd

  unsigned char iblk[BLOCKSIZE];
  if (readBlock(mountedDisk, openTable[FD].inode, iblk) < 0)
    return TFS_EIO;

  // return the file's creation time
  int modded;
  memcpy(&modded, iblk + OFF_MODIFIED_TIME, sizeof(int));
  return modded;
}

int tfs_getFileAccessedTime(fileDescriptor FD) {

  // same as above but for accessed time

  if (mountedDisk == -1)
    return TFS_ENOTMOUNTED; // not mounted
  if (FD < 0 || FD >= MAX_OPEN || !openTable[FD].inUse)
    return TFS_EBADFD; // bad fd

  unsigned char iblk[BLOCKSIZE];
  if (readBlock(mountedDisk, openTable[FD].inode, iblk) < 0)
    return TFS_EIO;

  // return the file's creation time
  int access;
  memcpy(&access, iblk + OFF_ACCESS_TIME, sizeof(int));
  return access;
}

/*
Writes 'buffer' of size 'size' (an entire file's content) to the file
system. Any previous content is lost. Sets the file pointer to 0 when
done. Returns a success/error code.
*/
int tfs_writeFile(fileDescriptor FD, char *buffer, int size) {

  // not mounted
  if (mountedDisk == -1)
    return TFS_ENOTMOUNTED;

  // file descriptor not in the resource table
  if (FD < 0 || FD >= MAX_OPEN || !openTable[FD].inUse)
    return TFS_EBADFD;

  unsigned char iblk[BLOCKSIZE];
  unsigned char eblk[BLOCKSIZE];
  int inode = openTable[FD].inode;
  if (readBlock(mountedDisk, inode, iblk) < 0)
    return TFS_EIO;

  int ro;
  memcpy(&ro, iblk + OFF_RW_MODE, sizeof(ro));

  if (ro != 0) {
    return TFS_ERONLY;
  }

  // free the old extent chain, if any
  int ext = iblk[OFF_LINK];
  while (ext != 0) {
    if (readBlock(mountedDisk, ext, eblk) < 0)
      return TFS_EIO;
    int next = eblk[OFF_LINK];
    freeBlock(ext);
    ext = next;
  }

  // Write the new content into a fresh chain of extent blocks.
  int first = 0; // first extent block number (0 = empty file)
  int prev = 0;  // previous extent, so we can link it to the next one
  int written = 0;
  while (written < size) {
    int b = allocBlock();
    if (b < 0)
      return b;

    int chunk = size - written;
    if (chunk > DATA_PER_BLOCK)
      chunk = DATA_PER_BLOCK;

    memset(eblk, 0, BLOCKSIZE);
    eblk[OFF_TYPE] = BLOCK_EXTENT;
    eblk[OFF_MAGIC] = TFS_MAGIC;
    eblk[OFF_LINK] = 0;

    memcpy(eblk + OFF_DATA, buffer + written, chunk);
    if (writeBlock(mountedDisk, b, eblk) < 0)
      return TFS_EIO;
    written += chunk;

    if (first == 0) {
      first = b;
    } else {
      // point the previous extent at this one
      unsigned char pblk[BLOCKSIZE];
      if (readBlock(mountedDisk, prev, pblk) < 0)
        return TFS_EIO;
      pblk[OFF_LINK] = b;
      if (writeBlock(mountedDisk, prev, pblk) < 0)
        return TFS_EIO;
    }
    prev = b;
  }

  // update the inode, reset the file pointer
  iblk[OFF_LINK] = first;
  memcpy(iblk + OFF_SIZE, &size, sizeof(int));

  // update modified time
  int now = (int)time(NULL);
  memcpy(iblk + OFF_MODIFIED_TIME, &now, sizeof(int));
  if (writeBlock(mountedDisk, inode, iblk) < 0)
    return TFS_EIO;

  openTable[FD].ptr = 0;
  return TFS_SUCCESS;
}

/*
Deletes a file and marks its blocks (inode + extents) as free on disk.
*/
int tfs_deleteFile(fileDescriptor FD) {

  // file not mounted. this one too
  if (mountedDisk == -1)
    return TFS_ENOTMOUNTED;
  if (FD < 0 || FD >= MAX_OPEN || !openTable[FD].inUse)
    return TFS_EBADFD;

  unsigned char iblk[BLOCKSIZE];
  unsigned char eblk[BLOCKSIZE];
  int inode = openTable[FD].inode;
  if (readBlock(mountedDisk, inode, iblk) < 0)
    return TFS_EIO;

  int ro;
  memcpy(&ro, iblk + OFF_RW_MODE, sizeof(ro));

  if (ro != 0) {
    return TFS_ERONLY;
  }

  // free every data extent, then the inode itself
  int ext = iblk[OFF_LINK];
  while (ext != 0) {
    if (readBlock(mountedDisk, ext, eblk) < 0)
      return TFS_EIO;
    int next = eblk[OFF_LINK];
    freeBlock(ext);
    ext = next;
  }
  freeBlock(inode);

  openTable[FD].inUse = 0;
  return TFS_SUCCESS;
}

/*
Reads one byte from the file at the current file pointer and copies it
to buffer, incrementing the pointer by one on success. Returns an error
(without incrementing) if the pointer is already past end of file.
*/
int tfs_readByte(fileDescriptor FD, char *buffer) {

  if (mountedDisk == -1)
    return TFS_ENOTMOUNTED;

  if (FD < 0 || FD >= MAX_OPEN || !openTable[FD].inUse)
    return TFS_EBADFD;

  unsigned char iblk[BLOCKSIZE];
  unsigned char eblk[BLOCKSIZE];
  int inode = openTable[FD].inode;
  int ptr = openTable[FD].ptr;
  if (readBlock(mountedDisk, inode, iblk) < 0)
    return TFS_EIO;

  int size;
  memcpy(&size, iblk + OFF_SIZE, sizeof(int));

  // file pointer is past the end of the file
  if (ptr >= size)
    return TFS_EEOF;

  // walk the extent chain down to the block that holds the target byte
  int ext = iblk[OFF_LINK];
  int skip = ptr / DATA_PER_BLOCK;
  for (int i = 0; i < skip; i++) {
    // as long as it doesn't fail
    if (readBlock(mountedDisk, ext, eblk) < 0)
      return TFS_EIO;
    ext = eblk[OFF_LINK];
  }

  // as long as it doesn't fail
  if (readBlock(mountedDisk, ext, eblk) < 0)
    return TFS_EIO;

  *buffer = eblk[OFF_DATA + (ptr % DATA_PER_BLOCK)];
  openTable[FD].ptr = ptr + 1;
  return TFS_SUCCESS;
}

/*
Changes the file pointer location to offset (absolute). Returns a
success/error code.
*/
int tfs_seek(fileDescriptor file_descriptor, int offset) {

  // no file system is mounted
  if (mountedDisk == -1) {
    return TFS_ENOTMOUNTED;
  }

  // if bad fd
  // file descriptor not in the resource table
  if (file_descriptor < 0 || file_descriptor >= MAX_OPEN ||
      !openTable[file_descriptor].inUse) {
    return TFS_EBADFD;
  }

  // seek offset out of range
  if (offset < 0) {
    return TFS_EBADSEEK;
  }

  openTable[file_descriptor].ptr = offset;
  return TFS_SUCCESS;
}

int tfs_makeRO(char *name) {

  // wasn't mounted
  if (mountedDisk == -1)
    return TFS_ENOTMOUNTED;

  // file name too long
  if (strlen(name) > 10)
    return TFS_ENAMELEN;

  unsigned char blk[BLOCKSIZE];
  int inode = -1;

  // look for an existing inode with this name
  for (int i = 1; i < numBlocks; i++) {
    if (readBlock(mountedDisk, i, blk) < 0)
      return TFS_EIO;

    // big if statement
    if (blk[OFF_TYPE] == BLOCK_INODE &&
        strcmp((char *)(blk + OFF_NAME), name) == 0) {

      // set access time to now
      int now = (int)time(NULL);
      memcpy(blk + OFF_ACCESS_TIME, &now, sizeof(int));

      int rw_only = 1;
      memcpy(blk + OFF_RW_MODE, &rw_only, sizeof(int));

      if (writeBlock(mountedDisk, i, blk) < 0)
        return TFS_EIO;

      inode = i;
      break;
    }
  }

  // Not found: error
  if (inode == -1) {

    return TFS_ENOFILE;
  }

  return TFS_SUCCESS;
}

int tfs_makeRW(char *name) {

  // wasn't mounted
  if (mountedDisk == -1)
    return TFS_ENOTMOUNTED;

  // file name too long
  if (strlen(name) > 10)
    return TFS_ENAMELEN;

  unsigned char blk[BLOCKSIZE];
  int inode = -1;

  // look for an existing inode with this name
  for (int i = 1; i < numBlocks; i++) {
    if (readBlock(mountedDisk, i, blk) < 0)
      return TFS_EIO;

    // big if statement
    if (blk[OFF_TYPE] == BLOCK_INODE &&
        strcmp((char *)(blk + OFF_NAME), name) == 0) {

      // set access time to now
      int now = (int)time(NULL);
      memcpy(blk + OFF_ACCESS_TIME, &now, sizeof(int));

      int rw = 0;
      memcpy(blk + OFF_RW_MODE, &rw, sizeof(int));

      if (writeBlock(mountedDisk, i, blk) < 0)
        return TFS_EIO;

      inode = i;
      break;
    }
  }

  // Not found: error
  if (inode == -1) {

    return TFS_ENOFILE;
  }

  return TFS_SUCCESS;
}

int tfs_writeByte(fileDescriptor FD, unsigned int data) {

  // not mounted
  if (mountedDisk == -1)
    return TFS_ENOTMOUNTED;

  // file descriptor not in the resource table
  if (FD < 0 || FD >= MAX_OPEN || !openTable[FD].inUse)
    return TFS_EBADFD;

  unsigned char iblk[BLOCKSIZE];
  unsigned char eblk[BLOCKSIZE];
  int inode = openTable[FD].inode;
  int ptr = openTable[FD].ptr;

  if (readBlock(mountedDisk, inode, iblk) < 0)
    return TFS_EIO;

  int ro;
  memcpy(&ro, iblk + OFF_RW_MODE, sizeof(ro));
  if (ro != 0) {
    return TFS_ERONLY;
  }

  int size;
  memcpy(&size, iblk + OFF_SIZE, sizeof(size));

  if (ptr < 0) {
    return TFS_EBADSEEK;
  }
  if (ptr >= size) { // don't write in uninitialized regions
    return TFS_EEOF;
  }

  int ext = iblk[OFF_LINK];
  int skip = ptr / DATA_PER_BLOCK;

  for (int i = 0; i < skip; i++) {
    if (ext == 0)
      return TFS_EIO;

    if (readBlock(mountedDisk, ext, eblk) < 0)
      return TFS_EIO;

    ext = eblk[OFF_LINK];
  }

  if (ext == 0)
    return TFS_EIO;

  // read target
  if (readBlock(mountedDisk, ext, eblk) < 0)
    return TFS_EIO;

  eblk[OFF_DATA + (ptr % DATA_PER_BLOCK)] = (unsigned char)(data & 0xff);

  if (writeBlock(mountedDisk, ext, eblk) < 0)
    return TFS_EIO;

  int now = (int)time(NULL);
  memcpy(iblk + OFF_MODIFIED_TIME, &now, sizeof(now));

  if (writeBlock(mountedDisk, inode, iblk) < 0)
    return TFS_EIO;

  openTable[FD].ptr = ptr + 1;
  return TFS_SUCCESS;
}
