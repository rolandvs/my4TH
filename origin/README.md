# my4TH
Things concerning the use my4TH

This repo holds the my4TH_tool. It is a program used to communicate from a host with the my4TH board.

I imported the source of the latest version (as it is not maintained using github). In `origin` you can find the original downloaded zip file.



## My4TH Tool Read Me
** This is My4TH **** www.mynor.org **** by Dennis Kuschel **

The unzipped directory contains the 'my4th' tool:

- build_my4th.sh        -- script to build the tool on Linux
- my4th.exe             -- pre-compiled executable for MS Windows systems
- LICENSE.txt           -- the license text of the Creative Commons License
- sources.tgz           -- source code archive


### Build Instructions

MS Windows:
  
- Simply use the executable myn4th.exe.
  
> IMPORTANT!
This tool was written for Linux. There is no guarantee that this tool will work properly on Windows. I tested it and found no problems with the data transfer functions, but other functions such as the built-in CPU simulation may not work correctly.
 
Linux:
  
- Run the shell script build_my4th.sh. This will create the executable 'my4th'.



### Version History

#### my4th v1.2
- Added support for the My4TH XS platform
- Added terminal mode option to the "exec line" command (Linux only)
- Bug fixed in the Forth loader which is added by the "write text file" command
- Removed gate level "real timing" simulation which did not work for My4TH

#### my4th v1.1
- Improved the stability of the serial link when a USB->RS232 converter cable is used.

> Note: Do not use Windows, use Linux. On Windows, uploading screens is damn slow.

#### my4th v1.0
- Initial version
