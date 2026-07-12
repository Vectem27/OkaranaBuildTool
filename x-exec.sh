#!/bin/bash

EXECUTABLE=OkaranaBuildTool
EXECUTABLE_DIR=bin

#cd ./"$EXECUTABLE_DIR" || exit 1
#./"$EXECUTABLE" "$@"

./"$EXECUTABLE_DIR"/"$EXECUTABLE" "$@"
    