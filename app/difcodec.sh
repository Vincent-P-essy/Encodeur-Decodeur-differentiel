#!/bin/bash
# Script wrapper pour lancer difcodec avec la bibliothèque

DIR="$( cd "$( dirname "${BASH_SOURCE[0]}" )" && pwd )"
export DYLD_LIBRARY_PATH="$DIR/../libdif:$DYLD_LIBRARY_PATH"
export LD_LIBRARY_PATH="$DIR/../libdif:$LD_LIBRARY_PATH"

"$DIR/difcodec" "$@"
