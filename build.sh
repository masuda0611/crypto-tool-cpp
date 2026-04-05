#!/bin/bash

# Crypto Tool C++ build script

set -e

echo "🔨 Building Crypto Tool (C++版)..."

if command -v clang++ &> /dev/null; then
    CXX=clang++
elif command -v g++ &> /dev/null; then
    CXX=g++
else
    echo "❌ エラー: コンパイラが見つかりません (g++ または clang++ が必要です)"
    exit 1
fi

echo "📦 コンパイラ: $CXX"

mkdir -p build

echo "⏳ コンパイル中..."
$CXX -std=c++17 -O2 -Wall -Wextra -c src/main.cpp -o build/main.o
clang -O2 -c src/aes.c -o build/aes.o
$CXX build/aes.o build/main.o -o build/crypto-tool

echo "✅ ビルド完了!"
echo "📍 実行ファイル: ./build/crypto-tool"
echo ""
echo "実行例:"
echo "  ./build/crypto-tool secret.txt -p mypassword"
echo "  ./build/crypto-tool secret.txt.enc --decrypt -p mypassword"
