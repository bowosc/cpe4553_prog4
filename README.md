FEATURES: DEG

Names: Bowman Edebohls, Isaac Pruett, Collin Wentzien

TinyFS Implementation:
Our TinyFS implementation is fully functional, as described in the assignment.

We used linked block allocation rather than indexed because it was way less code / more simple to implement. We also used linking for the free blocks, for the same reason, at the cost of potential fragmentation. Our link pointers are one byte.

We also chose to have writeFile rewrite the whole file (freeing the inode's whole extent chain, then allocating a new chain for the new buffer), rather than reusing existing blocks and only allocating/freeing the difference. This made the writing process slower, but made the logic far simpler and better matches the assignment ("previous content will be completely lost").

Additional Functionality:
Timestamps: We store three timestamps per file: creation time, last-modified time, and last-accessed time. The timestamps are stored as ints (4 bytes) in seconds from time(NULL) in the file's inode block at different offsets (20, 24, 28). All three are set to the current time when the inode is created (with tfs_openFile). Modified is updated on every tfs_writeFile and tfs_openFile. Accessed is updated whenever an existing file is re-opened with tfs_openFile. 
We also set up functions, tfs_readFileInfo returns the creation time for a given file (from the fileDescriptor). tfs_getFileModifiedTime returns the modified time and tfs_getFileAccessedTime returns the accessed time. These are shown in the demo with sleep calls to prove the change in timestamps second-over-second. On the limitation side,  one second is quite a lot of time for a computer. It could be useful in the future to implement microsecond-level timestamps.

Read-only and byte-level r/w operations support: Read-only support is done by setting a flag in the inode block for a file (the integer flag at byte offset 32). If the file should be read-only, the bit is 1. If the file should be read-write, the bit is 0. New files default to RW. The rules for read-only access are obeyed by all writer functions (`writeFile`, `writeByte`) and `deleteFile`. `makeRW` and `makeRO` are the two functions used to change the access type of the file, which sets the flag appropriately. For `writeByte` and `readByte`, the file pointer is used to determine which byte to read or write. Unlike `writeFile`, `writeByte` does not overwrite the whole file, but overwrites only the byte at the file pointer. For both operations, the file pointer is incremented automatically. Both byte-level operations return an error when the pointer is at or beyond EOF.

Disk encryption: Disk encryption is done by XTS and tweaked by block number so even if two blocks are identical, they are not encrypted identically. The superblock is intentionally left unencrypted since it holds the salt and the key check value, both of which must remain unencrypted to work properly. Despite this, no critical data is leaked, only things like the magic number, disk size, and the free list head, which are less critical to keep away from third parties. This implementation is strong against many attacks, primarily when the disk is unmounted, due to using PBKDF2-SHA256 with 100k iterations and XTS with block number tweaks. However, this encryption isn't perfect, since it can still be brute forced if a bad password was used, and has no protection against tampering. It's also pretty cool to use xxd tinyFSDisk to see all the encrypted blocks (and verify the encryption actually works!)

Limitations/bugs:
N/A

```sh

DELETE THIS BLOCK WHEN DONE


a README with:

First line should start with the word “FEATURES: “, followed by a series of capital letters back to back in alphabetical order, each corresponding to one of the “additional features” above. If you did not do any additional features, then just leave that line as “FEATURES: “, if you did for example features (a) and (d), then the first line of your README should be “FEATURES: AD”. If you did (e) and (f), then “FEATURES: EF”

Names of all partners

An explanation of how well your TinyFS implementation works, including tradeoffs you made and why

An explanation of which additional functionality areas you have chosen and how you have shown that it works.

Any limitations or bugs your file system has.


```
