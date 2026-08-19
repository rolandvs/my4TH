#!/bin/bash
#
#  Run this script in a Linux terminal to build the my4th tool.
#

PROGNAME=my4th

if [ ! -d source ]; then

  if [ ! -e sources.tgz ]; then
    echo "ERROR: Can not compile my4th tool (the file sources.tgz could not be found)"
    exit 1
  fi

  tar -xzf sources.tgz

  if [ ! -e source/makefile ]; then
    echo "ERROR: Can not compile my4th tool (failed to extract source code archive)"
    exit 1
  fi
  
fi


command -v make > /dev/null ; ret=$?
if [ "$ret" != "0" ]; then
  echo "ERROR: Can not continue because 'make' is not installed."
  echo "Please install the 'make'-package and run this script again."
  exit 1
fi

command -v gcc > /dev/null ; ret=$?
if [ "$ret" != "0" ]; then
  echo "ERROR: Can not continue because 'gcc' is not installed."
  echo "Please install the 'gcc'-package and run this script again."
  exit 1
fi


cd source
make clean all
cd ..


if [ ! -e source/$PROGNAME ]; then
  echo ""
  echo ""
  echo "ERROR: Failed to compile the my4th tool."
  echo "Please check if these packages are installed on your system:"
  echo "make, gcc"
  echo ""
  exit 1
fi

if [ -e $PROGNAME ]; then
  rm $PROGNAME
fi

cp source/$PROGNAME .

exit 0
