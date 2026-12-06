#include "blockdriver.h"
#include "tinyFS.h"
#include "tinyFS_errno.h"

#include <stdio.h>
#include <string.h>


int main() {

  int disk = openDisk("disk", BLOCKSIZE * 10);

  char write_buffer[BLOCKSIZE];
  strcpy(write_buffer, "hello disk");
  char write_buffer_2[BLOCKSIZE];
  strcpy(write_buffer_2, "goodbye disk");

  writeBlock(disk, 7, write_buffer);
  // writeBlock(disk, 8, buffer);
  // writeBlock(disk, 9, buffer);

  char read_space[BLOCKSIZE];
  readBlock(disk, 7, read_space);

  printf("Wrote: %s\n", write_buffer);
  printf("Read: %s\n", read_space);
  printf("Read 2x: %s\n", read_space);
  
  writeBlock(disk, 7, write_buffer_2);
  readBlock(disk, 7, read_space);

  printf("Wrote: %s\n", write_buffer_2);
  printf("Read: %s\n", read_space);

  closeDisk(disk);
  return 0;
}

 