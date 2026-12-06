#include "tinyFS.h"
#include "tinyFS_errno.h"
#include "blockdriver.h"

/* ---- Block type codes (byte 0 of every block) ---- */
#define BLOCK_SUPER  1
#define BLOCK_INODE  2
#define BLOCK_EXTENT 3
#define BLOCK_FREE   4

/* Magic number found at byte 1 of every block */
#define TFS_MAGIC 0x44

/*
 * Makes a blank TinyFS file system of size nBytes on the unix file
 * specified by 'filename'. Opens the file via libDisk, initializes all
 * data to 0x00, sets magic numbers, and initializes/writes the superblock
 * and free blocks. Returns a success/error code.
 */
int tfs_mkfs(char *filename, int nBytes) {
  /* TODO: format a new TinyFS disk. */
  (void)filename;
  (void)nBytes;
  return TFS_SUCCESS;
}

/*
 * Mounts the TinyFS file system located within 'diskname'. Verifies the
 * file system is the correct type (magic number). Only one file system
 * may be mounted at a time. Returns a success/error code.
 */
int tfs_mount(char *diskname) {
  /* TODO: open the disk, verify magic, read the superblock. */
  (void)diskname;
  return TFS_SUCCESS;
}

/*
 * Cleanly unmounts the currently mounted file system. Returns a
 * success/error code.
 */
int tfs_unmount(void) {
  /* TODO: flush state, close the disk, clear mounted state. */
  return TFS_SUCCESS;
}

/*
 * Creates or opens a file for reading and writing on the currently
 * mounted file system. Creates a dynamic resource table entry and returns
 * a file descriptor referencing that entry.
 */
fileDescriptor tfs_openFile(char *name) {
  /* TODO: find or create the inode, add a resource-table entry. */
  (void)name;
  return TFS_SUCCESS;
}

/*
 * Closes the file, de-allocates all system resources, and removes the
 * resource table entry.
 */
int tfs_closeFile(fileDescriptor FD) {
  /* TODO: remove the file's resource-table entry. */
  (void)FD;
  return TFS_SUCCESS;
}

/*
 * Writes 'buffer' of size 'size' (an entire file's content) to the file
 * system. Any previous content is lost. Sets the file pointer to 0 when
 * done. Returns a success/error code.
 */
int tfs_writeFile(fileDescriptor FD, char *buffer, int size) {
  /* TODO: free old extents, allocate new ones, write content. */
  (void)FD;
  (void)buffer;
  (void)size;
  return TFS_SUCCESS;
}

/*
 * Deletes a file and marks its blocks (inode + extents) as free on disk.
 */
int tfs_deleteFile(fileDescriptor FD) {
  /* TODO: free the inode and all data extents. */
  (void)FD;
  return TFS_SUCCESS;
}

/*
 * Reads one byte from the file at the current file pointer and copies it
 * to buffer, incrementing the pointer by one on success. Returns an error
 * (without incrementing) if the pointer is already past end of file.
 */
int tfs_readByte(fileDescriptor FD, char *buffer) {
  /* TODO: locate the byte at the file pointer and return it. */
  (void)FD;
  (void)buffer;
  return TFS_SUCCESS;
}

/*
 * Changes the file pointer location to offset (absolute). Returns a
 * success/error code.
 */
int tfs_seek(fileDescriptor FD, int offset) {
  /* TODO: validate and set the file pointer. */
  (void)FD;
  (void)offset;
  return TFS_SUCCESS;
}
