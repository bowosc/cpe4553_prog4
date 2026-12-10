FEATURES: DEG

Names: Bowman Edebohls, Isaac Pruett, Collin Wentzien

TinyFS Implementation:
Our TinyFS implementation is fully functional, as described in the assignment. 

We used linked block allocation rather than indexed because it was way less code / more simple to implement. We also used linking for the free blocks, for the same reason, at the cost of potential fragmentation. Our link pointers are one byte. 

We also chose to have writeFile rewrite the whole file (freeing the inode's whole extent chain, then allocating a new chain for the new buffer), rather than reusing existing blocks and only allocating/freeing the difference. This made the writing process slower, but made the logic far simpler and better matches the assignment ("previous content will be completely lost").

Additional Functionality:
Timestamps:
Read-only and write byte support:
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
