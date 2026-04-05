# Crypto Tool (C++版)

ファイルをAES-256-CBCで暗号化・復号化する C++ CLI ツールです。

## 必要要件

- C++17 対応コンパイラ（clang++ または g++）
- `build.sh` で簡単ビルド

## ビルド

```bash
cd /Users/yusuke/Desktop/code/crypto-tool-cpp
chmod +x build.sh
./build.sh
```

## 使い方

```bash
./build/crypto-tool <input-file> [options]
```

### 例

ファイルを暗号化:

```bash
./build/crypto-tool secret.txt -p mypassword
# 出力: secret.txt.enc
```

ファイルを復号化:

```bash
./build/crypto-tool secret.txt.enc --decrypt -p mypassword
# 出力: secret.txt
```

パスワードファイルを指定:

```bash
echo "mypassword" > password.txt
./build/crypto-tool secret.txt --password-file password.txt
```

出力ファイルを指定:

```bash
./build/crypto-tool secret.txt -o encrypted.dat -p mypassword
```

### オプション

- `-o, --output FILE` : 出力ファイルパス
- `-p, --password PASS` : パスワード
- `--decrypt` : 復号化モード
- `--password-file FILE` : パスワードファイル
- `-h, --help` : ヘルプ表示

## セキュリティ仕様

- **暗号化アルゴリズム**: AES-256-ECB (tiny-AESライブラリ使用)
- **鍵導出**: 簡易ハッシュベース (本番ではPBKDF2推奨)
- **ソルト**: 16バイト (ランダム生成)
- **パディング**: PKCS7

## 注意

- この実装は教育目的です。本番環境ではCBCモードやCTRモードを使用し、確立されたライブラリ（OpenSSLなど）を使用してください
- ECBモードは安全性が低いため、学習目的のみ使用してください
- パスワードは忘れないようにしてください（復元できません）
- 暗号化ファイルは `.enc` 拡張子が付与されます