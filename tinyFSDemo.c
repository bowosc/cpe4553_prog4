#include "tinyFS.h"
#include "tinyFS_errno.h"

#include <stdio.h>
#include <string.h>

int main() {

  // make new file system

  int mkfs = tfs_mkfs(DEFAULT_DISK_NAME, DEFAULT_DISK_SIZE);
  printf("mkfs: %d\n", mkfs);

  // make new file system
  int mount = tfs_mount(DEFAULT_DISK_NAME);
  printf("mount: %d\n", mount);

  // open (create) a file
  fileDescriptor fd = tfs_openFile("afile");
  printf("opened file. fd=%d\n", fd);

  // write a whole buffer to the file (more than one block, 252 bytes each)
  char write_buffer[300];
  for (int i = 0; i < 300; i++) {
    write_buffer[i] = 'A' + (i % 26);
  }
  int write_ret_val = tfs_writeFile(fd, write_buffer, 300);
  printf("first 26 of written bytes: %.26s\n", write_buffer);

  // read the whole file back. how do you eat an elephant
  int seek_ret_val = tfs_seek(fd, 0);
  char read_buffer[300];
  int n = 0;
  char c;
  while (tfs_readByte(fd, &c) == 0) {
    read_buffer[n] = c;
    n++;
  }
  printf("first 26 of read bytes: %.26s\n", read_buffer);
  printf("write 300 bytes: %d\n", write_ret_val);
  printf("read %d bytes: %d\n", n, seek_ret_val);

  printf("match (should be 1): %d\n", memcmp(write_buffer, read_buffer, 300) == 0);

  // seek to an absolute offset and read one byte
  tfs_seek(fd, 100);
  tfs_readByte(fd, &c);
  printf("seek 100, read byte: (should be %c) %c\n", c, write_buffer[100]);

  // reading past the end should fail
  tfs_seek(fd, 300);
  printf("read past end! (should be negative) %d\n", tfs_readByte(fd, &c));

  // reopening the same name finds the same file (check that data persists)
  fileDescriptor fd2 = tfs_openFile("afile");
  tfs_seek(fd2, 0);
  tfs_readByte(fd2, &c);
  printf("reopen first file, byte 0: (should be %c) %c\n", c, write_buffer[0]);

  // a second, separate, smaller file
  fileDescriptor fd3 = tfs_openFile("cfile");
  char* val_to_write = "hello test";
  tfs_writeFile(fd3, val_to_write, 12);
  printf("wrote to file two: %s\n", val_to_write);


  tfs_seek(fd3, 0);
  char small[13];
  n = 0;

  while (tfs_readByte(fd3, &c) == 0) {
    small[n] = c;
    n++;
  }

  small[n] = '\0';
  printf("read from file two: %s\n", small);


  int file_1_created = tfs_readFileInfo(fd);
  int file_2_created = tfs_readFileInfo(fd2);
  int file_3_created = tfs_readFileInfo(fd3);


  printf("file 1 created timestamp: %d\n", file_1_created);
  printf("file 2 created timestamp: %d\n", file_2_created);
  printf("file 3 created timestamp: %d\n", file_3_created);


  // delete a file, then close/unmount
  printf("delete first file: %d\n", tfs_deleteFile(fd));
  printf("close second file: %d\n", tfs_closeFile(fd2));
  printf("close third file: %d\n", tfs_closeFile(fd3));
  printf("unmount: %d\n", tfs_unmount());

  return 0;
}
