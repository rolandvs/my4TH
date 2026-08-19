# my4TH
Things concerning the use my4TH

This repo holds the my4TH_tool. It is a program used to communicate from a host with the my4TH board.

The latest version of the original source is imported  (as it is not maintained using github). In `origin` you can find the original downloaded zip file.

## my4TH tool
When trying to compile the my4TH-tool v1.2 under OSX the stuff that uses semaphores resulted in errors as OSX does not support this. In order to fix this the following changes were made:

- Makefile 
  - add a `build` directory for all `.o` and `.d` files so they do not appear in the `source` directory.
  - add detection of `Darwin` a.k.a. `MACOSX`
  - rules for building and cleaning
- opsystem.c
  - add semaphore handling for OSX in this file. Fortunately this was contained in a single file!
  - increased version to 1.2.1

Tested the generated `my4TH` on **OSX Tahoe 26.2** and it works fine. Of course the `/dev/tty*` names are different on OSX, so be aware. Here a command to read the first 4 screens from the EEPROM of the board:

```bash
 ./my4TH read /dev/tty.usbserial-2140 0 3 screens.txt
```



