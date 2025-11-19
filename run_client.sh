#!/bin/bash
if [ $# -ne 1 ]; then
    echo "Usage: $0 <filename>"
    echo "Example: $0 testfile.txt"
    exit 1
fi

echo "Requesting file: $1 from server at 127.0.0.1:8081..."
./client.exe 127.0.0.1 "$1"

