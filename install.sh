#!/bin/bash
# install.sh

echo "Checking for g++..."

if ! command -v g++ &> /dev/null; then
    echo "g++ not found. Installing..."
    if command -v apt &> /dev/null; then
        sudo apt update && sudo apt install -y g++
    elif command -v pacman &> /dev/null; then
        sudo pacman -Sy --noconfirm gcc
    elif command -v dnf &> /dev/null; then
        sudo dnf install -y gcc-c++
    else
        echo "Could not detect package manager. Please install g++ manually."
        exit 1
    fi
else
    echo "g++ is already installed!"
fi

echo "Building the project..."
g++ -std=c++17 out.cpp -o translator

if [ $? -eq 0 ]; then
    echo "Done! Run ./translator"
else
    echo "Build failed."
fi
